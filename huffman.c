/*
 * Huffman Coding File Compressor / Decompressor
 * Portable C11 implementation; preserves arbitrary binary input bytes.
 * Format: 8-byte magic "HFN1BIN\0", uint64 original length (big endian),
 * 256 uint64 frequencies (big endian), then MSB-first packed Huffman bits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#define SYMBOLS 256
#define MAGIC "HFN1BIN\0"
#define MAGIC_SIZE 8
#define HEADER_SIZE (MAGIC_SIZE + 8 + SYMBOLS * 8)

typedef struct Node { uint64_t freq; int symbol; struct Node *left, *right; uint32_t order; } Node;
typedef struct { Node *a[SYMBOLS * 2]; size_t n; uint32_t order; } Heap;
typedef struct { uint8_t bits[SYMBOLS]; unsigned len; } Code;

static void die(const char *s) { fprintf(stderr, "Error: %s\n", s); exit(EXIT_FAILURE); }
static Node *node_new(uint64_t f, int sym, Node *l, Node *r, uint32_t o) {
    Node *p = (Node *)malloc(sizeof *p); if (!p) die("out of memory");
    p->freq=f; p->symbol=sym; p->left=l; p->right=r; p->order=o; return p;
}
static int less(Node *a, Node *b) { return a->freq < b->freq || (a->freq == b->freq && a->order < b->order); }
static void push(Heap *h, Node *p) {
    size_t i=h->n++; while(i && less(p,h->a[(i-1)/2])) { h->a[i]=h->a[(i-1)/2]; i=(i-1)/2; } h->a[i]=p;
}
static Node *pop(Heap *h) {
    Node *v=h->a[0], *x=h->a[--h->n]; size_t i=0;
    while(i*2+1<h->n) { size_t c=i*2+1; if(c+1<h->n && less(h->a[c+1],h->a[c])) c++; if(!less(h->a[c],x)) break; h->a[i]=h->a[c]; i=c; }
    if(h->n) h->a[i]=x; return v;
}
static Node *build_tree(const uint64_t freq[SYMBOLS]) {
    Heap h={.n=0,.order=0};
    for(int i=0;i<SYMBOLS;i++) if(freq[i]) push(&h,node_new(freq[i],i,NULL,NULL,h.order++));
    if(!h.n) return NULL;
    if(h.n==1) { Node *leaf=pop(&h); return node_new(leaf->freq,-1,leaf,NULL,h.order++); }
    while(h.n>1) { Node *a=pop(&h), *b=pop(&h); if(UINT64_MAX-a->freq<b->freq) die("frequency overflow"); push(&h,node_new(a->freq+b->freq,-1,a,b,h.order++)); }
    return pop(&h);
}
static void make_codes(Node *n, Code codes[SYMBOLS], uint8_t path[SYMBOLS], unsigned depth) {
    if(!n) return;
    if(n->symbol>=0) { codes[n->symbol].len=depth; memcpy(codes[n->symbol].bits,path,depth); return; }
    path[depth]=0; make_codes(n->left,codes,path,depth+1);
    path[depth]=1; make_codes(n->right,codes,path,depth+1);
}
static void free_tree(Node *n) { if(n){free_tree(n->left);free_tree(n->right);free(n);} }
static void put_u64(FILE *f,uint64_t x) { for(int s=56;s>=0;s-=8) if(fputc((int)(x>>s)&255,f)==EOF) die("write failed"); }
static uint64_t get_u64(FILE *f) { uint64_t x=0; for(int i=0;i<8;i++){int c=fgetc(f);if(c==EOF)die("truncated header");x=(x<<8)|(unsigned)c;}return x; }
static void compress_file(const char *in,const char *out) {
    FILE *src=fopen(in,"rb"); if(!src) die("cannot open input");
    uint64_t freq[SYMBOLS]={0}, total=0; int c;
    while((c=fgetc(src))!=EOF){if(freq[c]==UINT64_MAX||total==UINT64_MAX)die("input too large");freq[c]++;total++;}
    if(ferror(src))die("input read failed"); rewind(src);
    Node *root=build_tree(freq); Code codes[SYMBOLS]={0}; uint8_t path[SYMBOLS]; make_codes(root,codes,path,0);
    FILE *dst=fopen(out,"wb"); if(!dst) die("cannot create output");
    if(fwrite(MAGIC,1,MAGIC_SIZE,dst)!=MAGIC_SIZE)die("write failed"); put_u64(dst,total); for(int i=0;i<SYMBOLS;i++)put_u64(dst,freq[i]);
    unsigned byte=0, used=0; uint64_t payload_bits=0;
    while((c=fgetc(src))!=EOF) {
        if(UINT64_MAX-payload_bits<codes[c].len)die("encoded bit count overflow");
        payload_bits+=codes[c].len;
        for(unsigned j=0;j<codes[c].len;j++){byte=(byte<<1)|codes[c].bits[j];if(++used==8){if(fputc((int)byte,dst)==EOF)die("write failed");byte=used=0;}}
    }
    if(used){byte <<= (8-used);if(fputc((int)byte,dst)==EOF)die("write failed");}
    if(ferror(src)||fclose(src)!=0||fclose(dst)!=0)die("file I/O failed");
    uint64_t archive_size=(uint64_t)HEADER_SIZE+payload_bits/8+(payload_bits%8!=0);
    printf("Compression complete.\nOriginal size: %llu bytes\nCompressed size: %llu bytes\n",(unsigned long long)total,(unsigned long long)archive_size);
    free_tree(root);
}
static void decompress_file(const char *in,const char *out) {
    FILE *src=fopen(in,"rb"); if(!src)die("cannot open compressed input"); char magic[MAGIC_SIZE];
    if(fread(magic,1,MAGIC_SIZE,src)!=MAGIC_SIZE||memcmp(magic,MAGIC,MAGIC_SIZE))die("not a supported HFN1BIN file");
    uint64_t total=get_u64(src),freq[SYMBOLS],sum=0;for(int i=0;i<SYMBOLS;i++){freq[i]=get_u64(src);if(UINT64_MAX-sum<freq[i])die("invalid frequency table");sum+=freq[i];}
    if(sum!=total)die("invalid header: length and frequencies disagree");
    Node *root=build_tree(freq); FILE *dst=fopen(out,"wb");if(!dst)die("cannot create output");
    if(total){if(!root)die("invalid empty tree");Node *cur=root;uint64_t written=0;int b;
        while(written<total && (b=fgetc(src))!=EOF){for(int bit=7;bit>=0&&written<total;bit--){cur=((b>>bit)&1)?cur->right:cur->left;if(!cur)die("corrupt bitstream");if(cur->symbol>=0){if(fputc(cur->symbol,dst)==EOF)die("write failed");written++;cur=root;}}}
        if(written!=total)die("truncated bitstream");
    }
    if(fclose(src)!=0||fclose(dst)!=0)die("file I/O failed");
    printf("Decompression complete.\nRestored size: %llu bytes\n",(unsigned long long)total);
    free_tree(root);
}
static void usage(const char *p){fprintf(stderr,"Usage:\n  %s c <input> <archive.huf>\n  %s d <archive.huf> <output>\n",p,p);}
int main(int argc,char **argv){if(argc!=4){usage(argv[0]);return 2;}if(!strcmp(argv[1],"c"))compress_file(argv[2],argv[3]);else if(!strcmp(argv[1],"d"))decompress_file(argv[2],argv[3]);else{usage(argv[0]);return 2;}return 0;}
