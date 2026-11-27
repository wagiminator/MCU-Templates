// ===================================================================================
// Basic FAT16/FAT32 File System Functions for SD Cards                       * v1.0 *
// ===================================================================================
//
// Lightweight file system for SD cards with a single 512-byte sector buffer and
// without dynamic memory. Directories are listed sorted without keeping lists in RAM
// (each step scans the directory again).
//
// Volume and directory functions available:
// -----------------------------------------
// FAT_mount()              mount first FAT16/FAT32 partition (and init SD card),
//                          returns 0 if successful
// FAT_first(dir, e)        get first listed entry of a directory (sorted), returns 1 if
//                          found
// FAT_step(dir, e, d)      get next (d=1) or previous (d=-1) listed entry after e
//                          (sorted, wraps around), returns 1 if found
// FAT_count(dir)           number of listed entries in a directory
// FAT_index(dir, e)        position of entry e in the sorted list (0: first)
// FAT_find(dir, name, e)   find entry by name (any entry, case-insensitive), returns 1
//                          if found (e can be 0 if only the result is needed)
// FAT_findCluster(dir,c,e) find listed entry by its first cluster c, returns 1 if found
// FAT_lastNumber(dir, p)   highest number n of the files named <p>nnnn.* (e.g. p="LOG")
// FAT_mkdir(dir, name)     create directory (8.3 name), returns its first cluster (also
//                          if it already exists), 0 on errors
// FAT_delete(dir, name)    delete file, returns 0 if successful
//
// File functions available:
// -------------------------
// FAT_open(f, e)           open file of entry e for reading
// FAT_read(f)              read next sector of the file into FAT_buffer, returns number
//                          of valid bytes (0: end of file or error)
// FAT_create(f, dir, name) create new empty file (8.3 name) for writing, returns 0 if
//                          successful (error if the name already exists)
// FAT_write(f, buf, len)   append len bytes from buffer to the file, returns 0 if ok
// FAT_close(f)             finish writing and store file size, returns 0 if successful
// FAT_patch(f, o, p, n)    overwrite n bytes at offset o (o + n <= 512) in the first
//                          sector of a closed file (e.g. sizes in a file header)
//
// FAT_buffer[512]          common sector buffer
//
// Directory entry (FAT_entry):
// ----------------------------
// name                     long name or 8.3 name (zero terminated)
// attr                     attributes (FAT_ATTR_DIR: directory)
// cluster                  first cluster (directories: use as dir parameter)
// size                     file size in bytes
//
// Notes:
// ------
// - Directories are given by their first cluster, 0 is the root directory. The parent
//   directory is found with FAT_find(dir, "..", &e): e.cluster (0: root).
// - Listed entries: directories and files with the extension FAT_EXT_FILTER, sorted
//   directories first, then alphabetically (case-insensitive). Hidden and system
//   entries and names starting with "." are not listed. FAT_find(), FAT_lastNumber()
//   and FAT_delete() see all entries.
// - Long file names are read (ASCII, other characters are shown as '?') and cut to
//   FAT_NAME_LEN - 1 characters. Entries are told apart by these characters, so names
//   should differ within them. New files and directories get 8.3 names (uppercase).
// - Only one file can be written at a time. While the last sector of the file is
//   incomplete (size not a multiple of 512), the SD card stays selected: no other
//   FAT/SD function and no other SPI device may be used until FAT_write() completes
//   the sector or FAT_close() is called.
// - The buffer given to FAT_write() must not be FAT_buffer.
// - The file size is stored by FAT_close(). After a power loss before that, the file
//   is empty and its clusters are lost (repair with chkdsk/fsck).
// - All functions use FAT_buffer. FAT12 (small volumes < 16MB) and exFAT (SDXC
//   cards > 32GB) are not supported, format these cards with FAT16 or FAT32.
// - Needs the sd library (sd.c, sd.h), about 720 bytes of RAM (incl. FAT_buffer) and
//   5..7KB of flash (incl. sd). For MCUs with 512 bytes of RAM or less (e.g. ATtiny814)
//   use the sd library alone with raw sectors.
//
// References:
// -----------
// - Microsoft:             FAT32 File System Specification (fatgen103)
// - ChaN (FatFs):          http://elm-chan.org/fsw/ff/
// - C64 Tapuino:           https://github.com/wagiminator/C64-Collection
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "sd.h"

// FAT parameters
#define FAT_INIT_SD           1       // 1: init SD card with FAT_mount()
#define FAT_NAME_LEN          40      // max. length of names incl. terminating zero
#define FAT_EXT_FILTER        ""      // list only files with this extension ("": all)
#define FAT_YEAR              2026    // date of new files and directories
#define FAT_MONTH             1
#define FAT_DAY               1

#define FAT_ATTR_DIR          0x10    // directory attribute

// Directory entry
typedef struct {
  char     name[FAT_NAME_LEN];        // long name or 8.3 name
  uint8_t  attr;                      // attributes (FAT_ATTR_DIR for directories)
  uint32_t cluster;                   // first cluster
  uint32_t size;                      // file size in bytes
} FAT_entry;

// File
typedef struct {
  uint32_t first;                     // first cluster (0: no data yet)
  uint32_t cluster;                   // current cluster
  uint32_t size;                      // file size in bytes
  uint32_t pos;                       // position (bytes read or written)
  uint8_t  sector;                    // next sector within the current cluster
  uint32_t entrySector;               // sector of the directory entry
  uint16_t entryOffset;               // offset of the directory entry in that sector
} FAT_file;

extern uint8_t FAT_buffer[512];       // common sector buffer

// Volume and directory functions
uint8_t  FAT_mount(void);
uint8_t  FAT_first(uint32_t dir, FAT_entry* e);
uint8_t  FAT_step(uint32_t dir, FAT_entry* e, int8_t d);
uint16_t FAT_count(uint32_t dir);
uint16_t FAT_index(uint32_t dir, const FAT_entry* e);
uint8_t  FAT_find(uint32_t dir, const char* name, FAT_entry* e);
uint8_t  FAT_findCluster(uint32_t dir, uint32_t cluster, FAT_entry* e);
uint16_t FAT_lastNumber(uint32_t dir, const char* prefix);
uint32_t FAT_mkdir(uint32_t dir, const char* name);
uint8_t  FAT_delete(uint32_t dir, const char* name);

// File functions
void     FAT_open(FAT_file* f, const FAT_entry* e);
uint16_t FAT_read(FAT_file* f);
uint8_t  FAT_create(FAT_file* f, uint32_t dir, const char* name);
uint8_t  FAT_write(FAT_file* f, const uint8_t* buf, uint16_t len);
uint8_t  FAT_close(FAT_file* f);
uint8_t  FAT_patch(FAT_file* f, uint16_t offset, const uint8_t* data, uint16_t len);

#ifdef __cplusplus
}
#endif
