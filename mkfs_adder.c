#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>
#include <errno.h>
#include <time.h>
#include <assert.h>
#include <sys/stat.h>
#define BS 4096u
#define INODE_SIZE 128u
#define ROOT_INO 1u
#define DIRECT_MAX 12
#pragma pack(push, 1)
typedef struct {
    // CREATE YOUR SUPERBLOCK HERE
    // ADD ALL FIELDS AS PROVIDED BY THE SPECIFICATION
    uint32_t magic;
    uint32_t version;
    uint32_t block_size;
    uint64_t total_blocks;
    uint64_t inode_count;
    uint64_t inode_bitmap_start;
    uint64_t inode_bitmap_blocks;
    uint64_t data_bitmap_start;
    uint64_t data_bitmap_blocks;
    uint64_t inode_table_start;
    uint64_t inode_table_blocks;
    uint64_t data_region_start;
    uint64_t data_region_blocks;
    uint64_t root_inode;
    uint64_t mtime_epoch;
    uint32_t flags; 
    // THIS FIELD SHOULD STAY AT THE END
    // ALL OTHER FIELDS SHOULD BE ABOVE THIS
    uint32_t checksum;            
} superblock_t;
#pragma pack(pop)
static_assert(sizeof(superblock_t) == 116, "superblock must fit in one block");
#pragma pack(push,1)
typedef struct {
    // CREATE YOUR INODE HERE
    // IF CREATED CORRECTLY, THE STATIC_ASSERT ERROR SHOULD BE GONE
    uint16_t mode;
    uint16_t links;
    uint32_t uid;
    uint32_t gid;
    uint64_t size_bytes;
    uint64_t atime;
    uint64_t mtime;
    uint64_t ctime;
    uint32_t direct[12];
    uint32_t reserved_0;
    uint32_t reserved_1;
    uint32_t reserved_2;
    uint32_t proj_id;
    uint32_t uid16_gid16;
    uint64_t xattr_ptr;
    // THIS FIELD SHOULD STAY AT THE END
    // ALL OTHER FIELDS SHOULD BE ABOVE THIS
    uint64_t inode_crc;   
} inode_t;
#pragma pack(pop)
static_assert(sizeof(inode_t)==INODE_SIZE, "inode size mismatch");
#pragma pack(push,1)
typedef struct {
    // CREATE YOUR DIRECTORY ENTRY STRUCTURE HERE
    // IF CREATED CORRECTLY, THE STATIC_ASSERT ERROR SHOULD BE GONE
    uint32_t inode_no;
    uint8_t type;
    char name[58];
    uint8_t  checksum; // XOR of bytes 0..62
} dirent64_t;
#pragma pack(pop)
static_assert(sizeof(dirent64_t)==64, "dirent size mismatch");
// ==========================DO NOT CHANGE THIS PORTION=========================
// These functions are there for your help. You should refer to the specifications to see how you can use them.
// ====================================CRC32====================================
uint32_t CRC32_TAB[256];
void crc32_init(void){
    for (uint32_t i=0;i<256;i++){
        uint32_t c=i;
        for(int j=0;j<8;j++) c = (c&1)?(0xEDB88320u^(c>>1)):(c>>1);
        CRC32_TAB[i]=c;
    }
}
uint32_t crc32(const void* data, size_t n){
    const uint8_t* p=(const uint8_t*)data; uint32_t c=0xFFFFFFFFu;
    for(size_t i=0;i<n;i++) c = CRC32_TAB[(c^p[i])&0xFF] ^ (c>>8);
    return c ^ 0xFFFFFFFFu;
}
// ====================================CRC32====================================
// WARNING: CALL THIS ONLY AFTER ALL OTHER SUPERBLOCK ELEMENTS HAVE BEEN FINALIZED
static uint32_t superblock_crc_finalize(superblock_t *sb) {
    sb->checksum = 0;
    uint32_t s = crc32((void *) sb, BS - 4);
    sb->checksum = s;
    return s;
}
// WARNING: CALL THIS ONLY AFTER ALL OTHER SUPERBLOCK ELEMENTS HAVE BEEN FINALIZED
void inode_crc_finalize(inode_t* ino){
    uint8_t tmp[INODE_SIZE]; memcpy(tmp, ino, INODE_SIZE);
    // zero crc area before computing
    memset(&tmp[120], 0, 8);
    uint32_t c = crc32(tmp, 120);
    ino->inode_crc = (uint64_t)c; 
}
// WARNING: CALL THIS ONLY AFTER ALL OTHER SUPERBLOCK ELEMENTS HAVE BEEN FINALIZED
void dirent_checksum_finalize(dirent64_t* de) {
    const uint8_t* p = (const uint8_t*)de;
    uint8_t x = 0;
    for (int i = 0; i < 63; i++) x ^= p[i];
    de->checksum = x;
}
int is_bit_set(uint8_t* bitmap, uint64_t bit) {
    return (bitmap[bit / 8] & (1 << (bit % 8))) != 0;
}
void set_bit(uint8_t* bitmap, uint64_t bit) {
    bitmap[bit / 8] |= (1 << (bit % 8));
}
uint64_t find_free_inode(uint8_t* inode_bitmap, uint64_t inode_count) {
    for (uint64_t i = 0; i < inode_count; i++) {
        if (!is_bit_set(inode_bitmap, i)) {
            return i + 1;
        }
    }
    return 0;
}
uint64_t find_free_data_block(uint8_t* data_bitmap, uint64_t data_blocks) {
    for (uint64_t i = 0; i < data_blocks; i++) {
        if (!is_bit_set(data_bitmap, i)) {
            return i;
        }
    }
    return UINT64_MAX;
}
int main(int argc, char* argv[]) {
    crc32_init();
    // WRITE YOUR DRIVER CODE HERE
    // PARSE YOUR CLI PARAMETERS
    // THEN ADD THE SPECIFIED FILE TO YOUR FILE SYSTEM
    // UPDATE THE .IMG FILE ON DISK
    char* input_image = NULL;
    char* output_image = NULL;
    char* filename = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            input_image = argv[++i];
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_image = argv[++i];
        } else if (strcmp(argv[i], "--file") == 0 && i + 1 < argc) {
            filename = argv[++i];
        }
    }   
    if (!input_image || !output_image || !filename) {
        fprintf(stderr, "Missing required parameters\n");
        return 1;
    } 
    struct stat file_stat;
    if (stat(filename, &file_stat) != 0) {
        perror("stat");
        return 1;
    }   
    if (!S_ISREG(file_stat.st_mode)) {
        fprintf(stderr, "Not a regular file\n");
        return 1;
    }  
    uint64_t file_size = (uint64_t)file_stat.st_size;
    uint64_t blocks_needed = (file_size + BS - 1) / BS;
    
    if (blocks_needed > DIRECT_MAX) {
        fprintf(stderr, "File too large for direct blocks only\n");
        return 1;
    }
    FILE* input_fp = fopen(input_image, "rb");
    if (!input_fp) {
        perror("fopen input");
        return 1;
    }  
    superblock_t sb;
    if (fread(&sb, sizeof(sb), 1, input_fp) != 1) {
        perror("fread superblock");
        fclose(input_fp);
        return 1;
    } 
    if (sb.magic != 0x4D565346) {
        fprintf(stderr, "Invalid filesystem magic\n");
        fclose(input_fp);
        return 1;
    } 
    uint8_t inode_bitmap[BS];
    fseek(input_fp, sb.inode_bitmap_start * BS, SEEK_SET);
    if (fread(inode_bitmap, BS, 1, input_fp) != 1) {
        perror("fread inode bitmap");
        fclose(input_fp);
        return 1;
    }   
    uint8_t data_bitmap[BS];
    fseek(input_fp, sb.data_bitmap_start * BS, SEEK_SET);
    if (fread(data_bitmap, BS, 1, input_fp) != 1) {
        perror("fread data bitmap");
        fclose(input_fp);
        return 1;
    }  
    uint64_t free_inode = find_free_inode(inode_bitmap, sb.inode_count);
    if (free_inode == 0) {
        fprintf(stderr, "No free inodes\n");
        fclose(input_fp);
        return 1;
    }   
    if (blocks_needed > 0) {
        for (uint64_t i = 0; i < blocks_needed; i++) {
            if (find_free_data_block(data_bitmap, sb.data_region_blocks) == UINT64_MAX) {
                fprintf(stderr, "Insufficient data blocks\n");
                fclose(input_fp);
                return 1;
            }
        }
    } 
    inode_t root_inode;
    fseek(input_fp, (sb.inode_table_start * BS) + ((ROOT_INO - 1) * INODE_SIZE), SEEK_SET);
    if (fread(&root_inode, sizeof(root_inode), 1, input_fp) != 1) {
        perror("fread root inode");
        fclose(input_fp);
        return 1;
    }    
    uint8_t root_data[BS];
    fseek(input_fp, (sb.data_region_start + root_inode.direct[0] - sb.data_region_start) * BS, SEEK_SET);
    if (fread(root_data, BS, 1, input_fp) != 1) {
        perror("fread root data");
        fclose(input_fp);
        return 1;
    }    
    dirent64_t* entries = (dirent64_t*)root_data;
    int entry_count = 2;
    while (entry_count < BS / sizeof(dirent64_t) && entries[entry_count].inode_no != 0) {
        entry_count++;
    }    
    if (entry_count >= BS / sizeof(dirent64_t)) {
        fprintf(stderr, "Root directory full\n");
        fclose(input_fp);
        return 1;
    }    
    char* basename = strrchr(filename, '/');
    basename = basename ? basename + 1 : filename;
    
    if (strlen(basename) >= 58) {
        fprintf(stderr, "Filename too long\n");
        fclose(input_fp);
        return 1;
    }    
    fclose(input_fp);
    
    FILE* file_fp = fopen(filename, "rb");
    if (!file_fp) {
        perror("fopen file");
        return 1;
    }    
    FILE* output_fp = fopen(output_image, "wb");
    if (!output_fp) {
        perror("fopen output");
        fclose(file_fp);
        return 1;
    }   
    input_fp = fopen(input_image, "rb");
    if (!input_fp) {
        perror("fopen input again");
        fclose(file_fp);
        fclose(output_fp);
        return 1;
    }   
    uint8_t block[BS];
    for (uint64_t i = 0; i < sb.total_blocks; i++) {
        fseek(input_fp, i * BS, SEEK_SET);
        if (fread(block, BS, 1, input_fp) != 1) {
            perror("fread block");
            break;
        }
        if (fwrite(block, BS, 1, output_fp) != 1) {
            perror("fwrite block");
            break;
        }
    }   
    fclose(input_fp);  
    set_bit(inode_bitmap, free_inode - 1);
    fseek(output_fp, sb.inode_bitmap_start * BS, SEEK_SET);
    fwrite(inode_bitmap, BS, 1, output_fp);
    time_t now = time(NULL);
    inode_t new_inode = {0};
    new_inode.mode = 0100000;
    new_inode.links = 1;
    new_inode.uid = 0;
    new_inode.gid = 0;
    new_inode.size_bytes = file_size;
    new_inode.atime = (uint64_t)now;
    new_inode.mtime = (uint64_t)now;
    new_inode.ctime = (uint64_t)now; 
    for (uint64_t i = 0; i < blocks_needed && i < DIRECT_MAX; i++) {
        uint64_t free_block = find_free_data_block(data_bitmap, sb.data_region_blocks);
        if (free_block == UINT64_MAX) break;   
        new_inode.direct[i] = (uint32_t)(sb.data_region_start + free_block);
        set_bit(data_bitmap, free_block);  
        uint8_t file_block[BS] = {0};
        size_t bytes_to_read = (file_size > BS) ? BS : file_size;
        if (file_size > 0) {
            fread(file_block, 1, bytes_to_read, file_fp);
            file_size -= bytes_to_read;
        }       
        fseek(output_fp, (sb.data_region_start + free_block) * BS, SEEK_SET);
        fwrite(file_block, BS, 1, output_fp);
    }    
    for (int i = blocks_needed; i < DIRECT_MAX; i++) {
        new_inode.direct[i] = 0;
    }   
    new_inode.reserved_0 = 0;
    new_inode.reserved_1 = 0;
    new_inode.reserved_2 = 0;
    new_inode.proj_id = 0;
    new_inode.uid16_gid16 = 0;
    new_inode.xattr_ptr = 0;  
    inode_crc_finalize(&new_inode);   
    fseek(output_fp, sb.data_bitmap_start * BS, SEEK_SET);
    fwrite(data_bitmap, BS, 1, output_fp);   
    fseek(output_fp, (sb.inode_table_start * BS) + ((free_inode - 1) * INODE_SIZE), SEEK_SET);
    fwrite(&new_inode, sizeof(new_inode), 1, output_fp);   
    dirent64_t new_entry = {0};
    new_entry.inode_no = (uint32_t)free_inode;
    new_entry.type = 1;
    strncpy(new_entry.name, basename, 57);
    new_entry.name[57] = '\0';
    dirent_checksum_finalize(&new_entry); 
    memcpy(&entries[entry_count], &new_entry, sizeof(new_entry));
    root_inode.links++;
    inode_crc_finalize(&root_inode);
    fseek(output_fp, (sb.inode_table_start * BS) + ((ROOT_INO - 1) * INODE_SIZE), SEEK_SET);
    fwrite(&root_inode, sizeof(root_inode), 1, output_fp);
    fseek(output_fp, (sb.data_region_start + root_inode.direct[0] - sb.data_region_start) * BS, SEEK_SET);
    fwrite(root_data, BS, 1, output_fp);
    fclose(file_fp);
    fclose(output_fp);
    return 0;
}
