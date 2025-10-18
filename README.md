# MiniVSFS - Minimal Virtual File System

A lightweight, inode-based file system implementation in C that creates and manages digital disk images. This project consists of two utilities: `mkfs_builder` for creating filesystems and `mkfs_adder` for adding files to existing filesystems.

## 📋 Table of Contents

- [Overview](#overview)
- [Features](#features)
- [System Requirements](#system-requirements)
- [Installation](#installation)
- [Usage](#usage)
- [File Structure](#file-structure)
- [Technical Specifications](#technical-specifications)
- [Examples](#examples)
- [Verification](#verification)
- [Error Handling](#error-handling)
- [Contributing](#contributing)
- [License](#license)

## 🎯 Overview

MiniVSFS is an educational filesystem implementation based on VSFS (Very Simple File System). It demonstrates fundamental concepts of filesystem design including:

- **Block allocation and management**
- **Inode-based file representation**
- **Bitmap tracking for free space**
- **Directory structures**
- **Data integrity through checksums**

This project is designed to help understand how operating systems manage files and storage at a low level.

## ✨ Features

### Core Functionality
- ✅ Create formatted filesystem images (180 KB - 4 GB)
- ✅ Add files to existing filesystems
- ✅ Support for up to 512 inodes (files/directories)
- ✅ 4 KB block size for efficient storage
- ✅ Root directory structure with "." and ".." entries
- ✅ Little-endian binary format for portability

### Data Integrity
- ✅ CRC32 checksums for superblocks
- ✅ Inode integrity verification
- ✅ Directory entry validation
- ✅ Automatic corruption detection

### Limitations
- ❌ No indirect pointer support (12 direct blocks max per file)
- ❌ Root directory only (no subdirectories)
- ❌ Maximum 12 blocks per file (~48 KB files)
- ❌ Read-only operations in this version

## 💻 System Requirements

- **OS**: Linux/Unix-based systems (Ubuntu, Fedora, macOS, etc.)
- **Compiler**: GCC or Clang with C17 support
- **Build Tools**: GNU Make (optional, can compile manually)
- **Storage**: Minimal (a few MB for compiled binaries and test images)

### Required Libraries
All required libraries are part of the C standard library:
- `stdio.h` - File I/O
- `stdlib.h` - Memory management
- `stdint.h` - Fixed-width integers
- `string.h` - String manipulation
- `time.h` - Timestamps
- `sys/stat.h` - File information

## 🔧 Installation

### Step 1: Clone or Download the Repository
```bash
# Clone using git
git clone https://github.com/yourusername/MiniVSFS.git
cd MiniVSFS

# Or extract the provided zip file
unzip MiniVSFS.zip
cd MiniVSFS
```

### Step 2: Compile the Programs

#### Option A: Manual Compilation (Recommended)
```bash
# Compile mkfs_builder
gcc -O2 -std=c17 -Wall -Wextra mkfs_builder.c -o mkfs_builder

# Compile mkfs_adder
gcc -O2 -std=c17 -Wall -Wextra mkfs_adder.c -o mkfs_adder
```

#### Option B: Using Make (if Makefile exists)
```bash
make
```

#### Option C: Compile All at Once
```bash
gcc -O2 -std=c17 -Wall -Wextra mkfs_builder.c mkfs_adder.c -o mkfs_tools
```

### Step 3: Verify Installation
```bash
# Check if binaries were created
ls -la mkfs_builder mkfs_adder

# Test basic help (these will show usage)
./mkfs_builder
./mkfs_adder
```

## 📖 Usage

### mkfs_builder - Create a Filesystem

**Purpose**: Creates a new, empty MiniVSFS filesystem image

**Syntax**:
```bash
./mkfs_builder --image <filename> --size-kib <size> --inodes <count>
```

**Parameters**:
| Parameter | Range | Description |
|-----------|-------|-------------|
| `--image` | - | Output filename for the filesystem image |
| `--size-kib` | 180-4096 | Filesystem size in kilobytes (must be multiple of 4) |
| `--inodes` | 128-512 | Maximum number of files/inodes |

**Examples**:
```bash
# Create a 512 KB filesystem with 128 inodes
./mkfs_builder --image myfs.img --size-kib 512 --inodes 128

# Create a 1 MB filesystem with 256 inodes
./mkfs_builder --image large.img --size-kib 1024 --inodes 256

# Create a 4 MB filesystem with 512 inodes
./mkfs_builder --image huge.img --size-kib 4096 --inodes 512
```

### mkfs_adder - Add Files to Filesystem

**Purpose**: Adds a file from the working directory to an existing filesystem

**Syntax**:
```bash
./mkfs_adder --input <input.img> --output <output.img> --file <filename>
```

**Parameters**:
| Parameter | Description |
|-----------|-------------|
| `--input` | Path to existing filesystem image |
| `--output` | Path for the new filesystem image |
| `--file` | Name of file to add (must be in current directory) |

**Examples**:
```bash
# Add a text file to the filesystem
./mkfs_adder --input myfs.img --output myfs_with_file.img --file document.txt

# Add a larger file
./mkfs_adder --input myfs.img --output myfs_final.img --file data.bin

# Add multiple files (run multiple times)
./mkfs_adder --input myfs.img --output temp1.img --file file1.txt
./mkfs_adder --input temp1.img --output temp2.img --file file2.txt
./mkfs_adder --input temp2.img --output myfs_final.img --file file3.txt
```

## 📁 File Structure

### Project Layout
```
MiniVSFS/
├── mkfs_builder.c          # Filesystem creation utility
├── mkfs_adder.c            # File addition utility
├── README.md               # This file
├── Makefile                # Build configuration (optional)
└── examples/               # Example files (optional)
    ├── sample1.txt
    ├── sample2.txt
    └── test_data.bin
```

### Generated Filesystem Structure
```
[Block 0]      Superblock (metadata table of contents)
[Block 1]      Inode Bitmap (tracks used inode slots)
[Block 2]      Data Bitmap (tracks used data blocks)
[Block 3-N]    Inode Table (file information cards)
[Block N+1-M]  Data Region (actual file content)
```

## 🔬 Technical Specifications

### Filesystem Parameters
| Parameter | Value | Description |
|-----------|-------|-------------|
| Block Size | 4,096 bytes | Standard filesystem block |
| Inode Size | 128 bytes | File metadata structure |
| Magic Number | 0x4D565346 | "MVSF" identifier |
| Max Inodes | 512 | Maximum files per filesystem |
| Direct Blocks | 12 | Max blocks per file (48 KB) |
| Format | Little-endian | Data byte order |

### Superblock Structure (116 bytes)
```c
magic                  - 4 bytes    - Filesystem identifier (0x4D565346)
version                - 4 bytes    - Format version
block_size             - 4 bytes    - Bytes per block (4096)
total_blocks           - 8 bytes    - Total filesystem blocks
inode_count            - 8 bytes    - Maximum inodes
inode_bitmap_start     - 8 bytes    - Block number
inode_bitmap_blocks    - 8 bytes    - Number of blocks
data_bitmap_start      - 8 bytes    - Block number
data_bitmap_blocks     - 8 bytes    - Number of blocks
inode_table_start      - 8 bytes    - Block number
inode_table_blocks     - 8 bytes    - Number of blocks
data_region_start      - 8 bytes    - Block number
data_region_blocks     - 8 bytes    - Number of blocks
root_inode             - 8 bytes    - Root directory inode (always 1)
mtime_epoch            - 8 bytes    - Creation time (Unix timestamp)
flags                  - 4 bytes    - Reserved flags
checksum               - 4 bytes    - CRC32 verification
```

### Inode Structure (128 bytes)
```c
mode                   - 2 bytes    - File type (040000 dir, 0100000 file)
links                  - 2 bytes    - Reference count
uid                    - 4 bytes    - User ID
gid                    - 4 bytes    - Group ID
size_bytes             - 8 bytes    - File size
atime                  - 8 bytes    - Last access time
mtime                  - 8 bytes    - Last modification time
ctime                  - 8 bytes    - Creation time
direct[12]             - 48 bytes   - Direct block pointers
reserved_0             - 4 bytes    - Reserved
reserved_1             - 4 bytes    - Reserved
reserved_2             - 4 bytes    - Reserved
proj_id                - 4 bytes    - Project ID
uid16_gid16            - 4 bytes    - Extended UID/GID
xattr_ptr              - 8 bytes    - Extended attributes
inode_crc              - 8 bytes    - CRC32 checksum
```

### Directory Entry Structure (64 bytes)
```c
inode_no               - 4 bytes    - Reference to inode
type                   - 1 byte     - Entry type (1=file, 2=directory)
name                   - 58 bytes   - Filename (null-terminated)
checksum               - 1 byte     - XOR checksum
```

## 📚 Examples

### Complete Workflow Example

```bash
# Step 1: Create a new filesystem (512 KB with 256 inodes)
./mkfs_builder --image filesystem.img --size-kib 512 --inodes 256

# Step 2: Create test files
echo "Hello, World!" > greeting.txt
echo "The quick brown fox" > story.txt
printf "Binary data" > data.bin

# Step 3: Add files to the filesystem
./mkfs_adder --input filesystem.img --output fs_step1.img --file greeting.txt
./mkfs_adder --input fs_step1.img --output fs_step2.img --file story.txt
./mkfs_adder --input fs_step2.img --output final.img --file data.bin

# Step 4: Verify the filesystem (see Verification section)
hexdump -C final.img | head -20
strings final.img | grep "Hello"
```

### Adding Large File Example

```bash
# Create a 30 KB file (fits in 8 blocks)
dd if=/dev/urandom of=largefile.bin bs=1K count=30

# Create filesystem with enough space
./mkfs_builder --image big.img --size-kib 1024 --inodes 128

# Add the large file
./mkfs_adder --input big.img --output big_final.img --file largefile.bin
```

## ✅ Verification

### Method 1: Hexdump Analysis
```bash
# View the superblock magic number
hexdump -C filesystem_with_file.img | head -1

# Expected output (MVSF magic):
# 00000000: 4653 564d ...
```

### Method 2: String Search
```bash
# Search for file content
strings filesystem_with_file.img | grep "greeting"

# Search for filename
strings filesystem_with_file.img | grep ".txt"
```

### Method 3: File Size Check
```bash
# Both images should be the same size
ls -lh filesystem.img final.img

# Output should show same size
```

### Method 4: Block Dump
```bash
# View inode bitmap (block 1)
dd if=final.img bs=4096 skip=1 count=1 | hexdump -C | head

# View data bitmap (block 2)
dd if=final.img bs=4096 skip=2 count=1 | hexdump -C | head

# View root directory (block 4+)
dd if=final.img bs=4096 skip=4 count=1 | hexdump -C | head
```

### Quick Verification Script
```bash
#!/bin/bash
echo "=== MiniVSFS Verification ==="
echo "1. Magic Number:"
hexdump -C $1 | head -1 | grep -o "4653 564d"

echo "2. File Content Check:"
strings $1 | grep -v "^$" | head -5

echo "3. Image Size:"
ls -lh $1
```

Save as `verify.sh` and run:
```bash
chmod +x verify.sh
./verify.sh filesystem_with_file.img
```

## ⚠️ Error Handling

### Common Errors and Solutions

#### Error: "Invalid parameters"
```
Cause: Missing or invalid command-line arguments
Solution: Check all required parameters are provided with correct ranges
./mkfs_builder --image fs.img --size-kib 512 --inodes 256
```

#### Error: "Insufficient space for data region"
```
Cause: Filesystem too small for requested inode count
Solution: Increase size-kib or decrease inode count
./mkfs_builder --image fs.img --size-kib 1024 --inodes 128
```

#### Error: "Invalid filesystem magic"
```
Cause: Input file is not a valid MiniVSFS image
Solution: Ensure input file is created by mkfs_builder
./mkfs_builder --image proper.img --size-kib 512 --inodes 256
```

#### Error: "File too large for direct blocks only"
```
Cause: File exceeds 48 KB (12 blocks × 4 KB)
Solution: Use a smaller file or see Limitations section
ls -lh yourfile  # Check file size
```

#### Error: "No free inodes"
```
Cause: All inode slots are filled
Solution: Create a new filesystem with more inodes
./mkfs_builder --image newfs.img --size-kib 512 --inodes 512
```

#### Error: "Insufficient data blocks"
```
Cause: Not enough free blocks for file content
Solution: Create a larger filesystem
./mkfs_builder --image largerfs.img --size-kib 2048 --inodes 256
```

#### Error: "Root directory full"
```
Cause: Maximum directory entries reached (64 entries)
Solution: Use multiple filesystems or remove entries (not implemented)
```

### Exit Codes
| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Error (invalid parameters, I/O error, etc.) |

## 🚀 Advanced Usage

### Creating Multiple Filesystems
```bash
# Create filesystems with different sizes
./mkfs_builder --image small.img --size-kib 256 --inodes 128
./mkfs_builder --image medium.img --size-kib 1024 --inodes 256
./mkfs_builder --image large.img --size-kib 4096 --inodes 512
```

### Batch Adding Files
```bash
# Add multiple files in sequence
IMG="base.img"
for file in *.txt; do
    ./mkfs_adder --input $IMG --output temp.img --file $file
    IMG="temp.img"
done
mv temp.img final.img
```

### Performance Testing
```bash
# Create maximum size filesystem
time ./mkfs_builder --image maxsize.img --size-kib 4096 --inodes 512

# Add files and measure time
time ./mkfs_adder --input maxsize.img --output result.img --file testfile
```

## 📝 Building from Source

### Using GCC Directly
```bash
# With optimization and all warnings
gcc -O2 -std=c17 -Wall -Wextra mkfs_builder.c -o mkfs_builder
gcc -O2 -std=c17 -Wall -Wextra mkfs_adder.c -o mkfs_adder
```

### Using Clang
```bash
clang -O2 -std=c17 -Wall -Wextra mkfs_builder.c -o mkfs_builder
clang -O2 -std=c17 -Wall -Wextra mkfs_adder.c -o mkfs_adder
```

### Debug Build
```bash
# With debug symbols and no optimization
gcc -g -std=c17 -Wall -Wextra mkfs_builder.c -o mkfs_builder
gdb ./mkfs_builder  # Run with debugger
```

## 🔍 How It Works

### mkfs_builder Process
1. **Parse arguments**: Validate command-line parameters
2. **Calculate layout**: Determine block allocation
3. **Create superblock**: Write filesystem header
4. **Create bitmaps**: Initialize allocation tracking
5. **Create inode table**: Set up file metadata storage
6. **Create root directory**: Initialize "." and ".." entries
7. **Write image**: Save all structures to disk

### mkfs_adder Process
1. **Parse arguments**: Get input file, output file, and file to add
2. **Validate file**: Check file exists and is reasonable size
3. **Read existing filesystem**: Load superblock and bitmaps
4. **Copy filesystem**: Duplicate entire image to output
5. **Find free slots**: Locate available inode and blocks
6. **Read file content**: Load file data into memory
7. **Write file blocks**: Store content in data region
8. **Create inode**: Write file metadata
9. **Add directory entry**: Register file in root directory
10. **Update structures**: Save bitmaps and updated information

## 🔐 Data Integrity

### Checksum Verification
```c
// CRC32 checks superblock integrity
superblock_crc_finalize(&sb);

// CRC32 checks inode integrity
inode_crc_finalize(&inode);

// XOR checksum protects directory entries
dirent_checksum_finalize(&entry);
```

### Bitmap Tracking
- Inode bitmap prevents duplicate inode allocation
- Data bitmap prevents data block corruption
- Both updated atomically with filesystem writes

## 📖 Learning Resources

### Concepts Demonstrated
- **File systems**: How data is organized on disk
- **Inodes**: Metadata structures for files
- **Bitmaps**: Space tracking and allocation
- **Binary I/O**: Reading/writing raw bytes
- **Checksums**: Data integrity verification
- **Little-endian**: Byte order considerations

### Related Topics
- [UNIX Filesystem](https://en.wikipedia.org/wiki/File_system)
- [Inode](https://en.wikipedia.org/wiki/Inode)
- [CRC32](https://en.wikipedia.org/wiki/Cyclic_redundancy_check)
- [Block Allocation](https://www.kernel.org/doc/html/latest/filesystems/)

## 🐛 Known Limitations

1. **No indirect blocks**: Files limited to 48 KB maximum
2. **Single directory**: Only root directory supported
3. **64 directory entries**: Maximum files per filesystem
4. **Read-only**: Cannot modify files after addition
5. **No permissions**: No advanced security features
6. **No hard links**: Each file has single reference
7. **No sparse files**: Must allocate contiguous blocks

## 🔮 Future Enhancements

- [ ] Add read functionality to retrieve files
- [ ] Implement indirect block pointers for larger files
- [ ] Support subdirectories
- [ ] Add file deletion capability
- [ ] Implement file modification
- [ ] Add permission support
- [ ] Create filesystem checker (fsck)
- [ ] Add compression support

## 📄 License

This project is provided as-is for educational purposes. Use and modify freely for learning and academic projects.

## 👥 Contributors

- **Original Design**: Based on VSFS filesystem concepts
- **Implementation**: MiniVSFS Project Team

## 📞 Support

### Getting Help
1. Check the **Verification** section
2. Review the **Error Handling** section
3. Consult **Technical Specifications**
4. Look at **Examples** for usage patterns

### Reporting Issues
When reporting issues, include:
- Command used
- Error message received
- File sizes involved
- System information (`uname -a`)
- Steps to reproduce

## 📊 Statistics

### Filesystem Capacity
| Size (KB) | Blocks | Max Files | Max Data |
|-----------|--------|-----------|----------|
| 256       | 64     | 128       | ~2.5 MB |
| 512       | 128    | 256       | ~5 MB   |
| 1024      | 256    | 512       | ~10 MB  |
| 4096      | 1024   | 512       | ~40 MB  |

### File Limits
| Aspect | Limit |
|--------|-------|
| Max file size | 48 KB (12 blocks) |
| Max filename | 57 characters |
| Max files per dir | 64 entries |
| Max total files | Based on inode count |

---

**Last Updated**: September 2024  
**Version**: 1.0  
**Status**: Production Ready

For more information, please refer to the inline code comments and the technical specifications section.
