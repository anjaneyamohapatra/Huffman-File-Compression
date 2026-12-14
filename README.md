# Huffman File Compression and Decompression

A file compression and decompression utility developed in **C programming language** using the **Huffman Coding algorithm**.

This project demonstrates lossless data compression by assigning variable-length binary codes to characters based on their frequency of occurrence.

## Overview

Huffman Coding is a lossless data compression technique that reduces file size by assigning shorter binary codes to frequently occurring characters and longer codes to less frequent characters.

This application allows users to compress files into a custom `.huf` archive format and restore them to their original form without losing any data.

## Features

- **Lossless Compression:** Restores the original file without data loss.
- **Huffman Coding:** Uses frequency-based variable-length encoding.
- **File Compression:** Converts input files into `.huf` archives.
- **File Decompression:** Reconstructs original files from compressed archives.
- **Binary File Support:** Handles arbitrary binary input bytes.
- **Archive Validation:** Checks archive signatures, headers, and compressed bitstreams.
- **Command-Line Interface:** Provides simple commands for compression and decompression.

## Technologies Used

- C Programming Language
- Huffman Coding Algorithm
- Data Structures
- Binary File Handling
- Priority Queue (Min-Heap)
- Dynamic Memory Allocation

## Project Structure

```text
Huffman-File-Compression/
│
├── huffman.c
├── samples/
│   ├── sample.txt
│   ├── sample.huf
│   ├── large_sample.txt
│   └── large_sample.huf
│
├── tests/
│   ├── badmagic.huf
│   └── truncated.huf
│
├── README.md
└── .gitignore
```

## How It Works

The project follows these main steps:

1. **Frequency Calculation:** Reads the input file and calculates the frequency of each byte.
2. **Huffman Tree Construction:** Builds a Huffman tree using a Min-Heap.
3. **Code Generation:** Generates binary codes based on the tree structure.
4. **Compression:** Encodes the input data and stores the resulting bits in a `.huf` archive.
5. **Decompression:** Reads the archive, reconstructs the Huffman tree, and decodes the original data.

## Installation and Execution

### 1. Clone the Repository

```bash
git clone https://github.com/anjaneyamohapatra/Huffman-File-Compression.git
```

### 2. Navigate to the Project Directory

```bash
cd Huffman-File-Compression
```

### 3. Compile the Program

Using GCC:

```bash
gcc -std=c11 -O2 huffman.c -o huffman
```

Or using Clang:

```bash
clang -std=c11 -O2 huffman.c -o huffman
```

### 4. Compress a File

```bash
./huffman c input.txt output.huf
```

### 5. Decompress a File

```bash
./huffman d output.huf restored.txt
```

## Sample Execution

**Compression:**

```bash
./huffman c samples/sample.txt samples/output.huf
```

**Decompression:**

```bash
./huffman d samples/output.huf samples/restored.txt
```

**Verify the restored file:**

```bash
cmp samples/sample.txt samples/restored.txt
```

If the command produces no output, both files are identical.

## Testing

The implementation has been tested with:

- Small text files.
- Larger text files.
- Compression and decompression round-trip verification.
- Invalid archive signatures.
- Truncated compressed bitstreams.

## Sample Compression Result

| Input File | Original Size | Compressed Size |
|---|---:|---:|
| Large sample | 120,000 bytes | 67,564 bytes |

**Space saved:** Approximately 43.7%.

*Note: Compression efficiency depends on the input data. Small files may become larger because the archive contains a frequency-table header.*

## Learning Outcomes

Through this project, I explored:

- Implementation of the Huffman Coding algorithm.
- Binary trees and Min-Heap data structures.
- Lossless data compression techniques.
- File handling in C.
- Bit-level encoding and decoding.
- Memory management and error handling.

## Author

**Anjaneya Mohapatra**  
MCA Student | NIST University

GitHub: [@anjaneyamohapatra](https://github.com/anjaneyamohapatra)

---

If you find this project useful, feel free to explore the repository and learn more about Huffman Coding.
