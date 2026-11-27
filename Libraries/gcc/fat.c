// ===================================================================================
// Basic FAT16/FAT32 File System Functions for SD Cards                       * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "fat.h"

uint8_t FAT_buffer[512];                // common sector buffer

// Volume parameters
static struct {
  uint8_t  type;                        // 16 or 32 (0: not mounted)
  uint8_t  spc;                         // sectors per cluster
  uint8_t  fats;                        // number of FATs
  uint8_t  infoDone;                    // FSInfo free count already invalidated
  uint16_t rootSectors;                 // FAT16: sectors of the root directory
  uint32_t fatStart;                    // first sector of the first FAT
  uint32_t fatSize;                     // sectors per FAT
  uint32_t rootStart;                   // FAT16: first sector of the root directory
  uint32_t rootCluster;                 // FAT32: first cluster of the root directory
  uint32_t dataStart;                   // first sector of cluster 2
  uint32_t maxCluster;                  // highest cluster number
  uint32_t fsInfo;                      // FAT32: sector of the FSInfo structure (0: none)
  uint32_t freeHint;                    // start of the search for free clusters
} FAT;

// Date and time of new entries
#define FAT_DATE              (((FAT_YEAR - 1980) << 9) | (FAT_MONTH << 5) | FAT_DAY)
#define FAT_TIME              (12 << 11)  // 12:00:00

// Little endian access to the sector buffer
#define rd16(p)               ((uint16_t)(p)[0] | ((uint16_t)(p)[1] << 8))
#define rd32(p)               ((uint32_t)rd16(p) | ((uint32_t)rd16((p) + 2) << 16))

static void wr16(uint8_t* p, uint16_t v) {
  p[0] = v;
  p[1] = v >> 8;
}

static void wr32(uint8_t* p, uint32_t v) {
  wr16(p, v);
  wr16(p + 2, v >> 16);
}

// Fill and copy memory (no C library needed)
static void FAT_fill(uint8_t* d, uint8_t v, uint16_t n) {
  while(n--) *d++ = v;
}

static void FAT_copy(void* dst, const void* src, uint16_t n) {
  uint8_t* d = (uint8_t*)dst;
  const uint8_t* s = (const uint8_t*)src;
  while(n--) *d++ = *s++;
}

// Uppercase of an ASCII character
static char FAT_upper(char c) {
  return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

// First sector of a cluster
static uint32_t FAT_lba(uint32_t cl) {
  return FAT.dataStart + (cl - 2) * FAT.spc;
}

// ===================================================================================
// Mount
// ===================================================================================

// Check if the buffer holds a FAT boot sector (volume boot record)
static uint8_t FAT_isVBR(void) {
  return (FAT_buffer[0] == 0xEB || FAT_buffer[0] == 0xE9)
      && rd16(FAT_buffer + 11) == 512 && FAT_buffer[13]
      && (FAT_buffer[16] == 1 || FAT_buffer[16] == 2);
}

// Mount first FAT16/FAT32 partition, returns 0 if successful
uint8_t FAT_mount(void) {
  uint32_t vbr = 0, total, clusters;
  uint16_t rootEntries;
  uint8_t  i;
  uint8_t* p;

  FAT.type = 0;
  #if FAT_INIT_SD > 0
  if(SD_init()) return 1;
  #endif
  if(SD_read(0, FAT_buffer)) return 1;
  if(FAT_buffer[510] != 0x55 || FAT_buffer[511] != 0xAA) return 2;

  // Sector 0 is either the boot sector itself or a master boot record
  if(!FAT_isVBR()) {
    for(i = 0; i < 4; i++) {
      p = FAT_buffer + 446 + i * 16;
      if(p[4] && rd32(p + 8)) {
        vbr = rd32(p + 8);
        break;
      }
    }
    if(i == 4) return 3;
    if(SD_read(vbr, FAT_buffer)) return 1;
    if(!FAT_isVBR()) return 3;
  }

  // Read the BIOS parameter block
  FAT.spc       = FAT_buffer[13];
  FAT.fats      = FAT_buffer[16];
  FAT.fatStart  = vbr + rd16(FAT_buffer + 14);
  rootEntries   = rd16(FAT_buffer + 17);
  FAT.fatSize   = rd16(FAT_buffer + 22);
  if(!FAT.fatSize) FAT.fatSize = rd32(FAT_buffer + 36);
  total         = rd16(FAT_buffer + 19);
  if(!total) total = rd32(FAT_buffer + 32);

  FAT.rootStart   = FAT.fatStart + FAT.fats * FAT.fatSize;
  FAT.rootSectors = (rootEntries + 15) >> 4;
  FAT.dataStart   = FAT.rootStart + FAT.rootSectors;
  clusters        = (total - (FAT.dataStart - vbr)) / FAT.spc;
  FAT.maxCluster  = clusters + 1;
  FAT.freeHint    = 2;
  FAT.infoDone    = 0;
  FAT.fsInfo      = 0;
  FAT.rootCluster = 0;

  // The number of clusters decides the FAT type
  if(clusters < 4085) return 4;                 // FAT12 is not supported
  if(clusters >= 65525) {
    FAT.rootCluster = rd32(FAT_buffer + 44);
    if(rd16(FAT_buffer + 48)) FAT.fsInfo = vbr + rd16(FAT_buffer + 48);
    FAT.type = 32;
  }
  else FAT.type = 16;
  return 0;
}

// ===================================================================================
// File Allocation Table
// ===================================================================================

// Sector and offset of the FAT entry of a cluster
static uint32_t FAT_entryPos(uint32_t cl, uint16_t* offset) {
  if(FAT.type == 16) {
    *offset = (cl & 255) << 1;
    return FAT.fatStart + (cl >> 8);
  }
  *offset = (cl & 127) << 2;
  return FAT.fatStart + (cl >> 7);
}

// Get FAT entry from the sector in the buffer
static uint32_t FAT_getEntry(uint16_t offset) {
  if(FAT.type == 16) return rd16(FAT_buffer + offset);
  return rd32(FAT_buffer + offset) & 0x0FFFFFFF;
}

// Set FAT entry in the sector in the buffer (FAT32: keep the upper 4 bits)
static void FAT_putEntry(uint16_t offset, uint32_t value) {
  if(FAT.type == 16) wr16(FAT_buffer + offset, value);
  else wr32(FAT_buffer + offset, (rd32(FAT_buffer + offset) & 0xF0000000) | value);
}

// Write the sector in the buffer to all FATs, returns 0 if successful
static uint8_t FAT_writeFAT(uint32_t lba) {
  uint8_t i;
  for(i = 0; i < FAT.fats; i++) {
    if(SD_write(lba, FAT_buffer)) return 1;
    lba += FAT.fatSize;
  }
  return 0;
}

// Next cluster of a chain, 0 at the end of the chain or on errors
static uint32_t FAT_next(uint32_t cl) {
  uint16_t offset;
  uint32_t lba = FAT_entryPos(cl, &offset);
  if(SD_read(lba, FAT_buffer)) return 0;
  cl = FAT_getEntry(offset);
  if(cl < 2 || cl > FAT.maxCluster) return 0;
  return cl;
}

// FAT32: the free cluster count of the FSInfo is no longer valid
static void FAT_invalidateInfo(void) {
  if(!FAT.fsInfo || FAT.infoDone) return;
  FAT.infoDone = 1;
  if(!SD_read(FAT.fsInfo, FAT_buffer) && rd32(FAT_buffer) == 0x41615252) {
    wr32(FAT_buffer + 488, 0xFFFFFFFF);
    SD_write(FAT.fsInfo, FAT_buffer);
  }
}

// Find a free cluster, mark it as end of chain and append it to the chain of cluster
// prev (0: new chain). Returns the new cluster, 0 if the card is full or on errors.
static uint32_t FAT_alloc(uint32_t prev) {
  uint32_t cl = FAT.freeHint, lba, last = 0;
  uint32_t count = FAT.maxCluster - 1;
  uint16_t offset;

  // Search the FAT for a free entry
  while(1) {
    if(!count--) return 0;                      // no free cluster
    if(cl > FAT.maxCluster) cl = 2;
    lba = FAT_entryPos(cl, &offset);
    if(lba != last) {
      if(SD_read(lba, FAT_buffer)) return 0;
      last = lba;
    }
    if(!FAT_getEntry(offset)) break;
    cl++;
  }

  // Mark it as end of chain
  FAT_putEntry(offset, 0x0FFFFFFF);
  if(FAT_writeFAT(lba)) return 0;
  FAT.freeHint = cl + 1;

  // Link it to the previous cluster
  if(prev) {
    lba = FAT_entryPos(prev, &offset);
    if(SD_read(lba, FAT_buffer)) return 0;
    FAT_putEntry(offset, cl);
    if(FAT_writeFAT(lba)) return 0;
  }
  FAT_invalidateInfo();
  return cl;
}

// Free a cluster chain, returns 0 if successful
static uint8_t FAT_freeChain(uint32_t cl) {
  uint32_t lba, last = 0;
  uint16_t offset;

  while(cl >= 2 && cl <= FAT.maxCluster) {
    lba = FAT_entryPos(cl, &offset);
    if(lba != last) {
      if(last && FAT_writeFAT(last)) return 1;
      if(SD_read(lba, FAT_buffer)) return 1;
      last = lba;
    }
    if(cl < FAT.freeHint) FAT.freeHint = cl;
    cl = FAT_getEntry(offset);
    FAT_putEntry(offset, 0);
  }
  if(last && FAT_writeFAT(last)) return 1;
  FAT_invalidateInfo();
  return 0;
}

// Fill all sectors of a cluster with zeros (buffer stays cleared), returns 0 if ok
static uint8_t FAT_clearCluster(uint32_t cl) {
  uint32_t lba = FAT_lba(cl);
  uint8_t  i;
  FAT_fill(FAT_buffer, 0, 512);
  for(i = 0; i < FAT.spc; i++) {
    if(SD_write(lba + i, FAT_buffer)) return 1;
  }
  return 0;
}

// ===================================================================================
// Directory Walk (all 32-byte slots of a directory)
// ===================================================================================
static uint8_t* FAT_d;                  // current slot in the buffer
static uint16_t FAT_slot;               // number of the current slot
static uint32_t FAT_slotSector;         // sector of the current slot
static uint16_t FAT_slotOffset;         // offset of the current slot in that sector
static uint32_t FAT_lastCl;             // last cluster of the directory (0: FAT16 root)
static uint8_t  FAT_dirty;              // 1: write the sector back after the callback

// Call cb() for every slot of a directory. cb() returns 1 to stop. If cb() sets
// FAT_dirty, the sector is written back. Returns 0 if stopped, 1 at the end of the
// directory, 2 on errors.
static uint8_t FAT_walk(uint32_t dir, uint8_t (*cb)(void)) {
  uint32_t cl, lba;
  uint16_t secs, offset;
  uint8_t  s, stop;

  if(!FAT.type) return 2;
  cl = dir ? dir : FAT.rootCluster;
  FAT_slot = 0;
  while(1) {
    FAT_lastCl = cl;
    if(cl) { lba = FAT_lba(cl); secs = FAT.spc; }
    else   { lba = FAT.rootStart; secs = FAT.rootSectors; }

    for(s = 0; s < secs; s++, lba++) {
      if(SD_read(lba, FAT_buffer)) return 2;
      FAT_dirty = 0;
      stop = 0;
      for(offset = 0; offset < 512; offset += 32) {
        FAT_d = FAT_buffer + offset;
        FAT_slotSector = lba;
        FAT_slotOffset = offset;
        stop = cb();
        if(stop) break;
        FAT_slot++;
      }
      if(FAT_dirty && SD_write(lba, FAT_buffer)) return 2;
      if(stop) return 0;
    }
    if(!cl) return 1;                           // end of the FAT16 root directory
    cl = FAT_next(cl);
    if(!cl) return 1;
  }
}

// ===================================================================================
// Directory Scan (parsed entries)
// ===================================================================================
static FAT_entry FAT_scratch;           // entry being read
static FAT_entry FAT_best;              // best match of a search
static const FAT_entry* FAT_ref;        // reference entry of a search
static uint8_t (*FAT_cb)(void);         // callback for every entry
static uint8_t  FAT_all;                // 1: all entries, 0: listed entries only
static uint8_t  FAT_lfnOK;              // long name parts are valid
static uint8_t  FAT_lfnNext;            // number of the next long name part
static uint8_t  FAT_lfnSum;             // checksum of the long name
static uint16_t FAT_lfnSlot;            // first slot of the long name
static uint16_t FAT_startSlot;          // first slot of the entry read
static uint16_t FAT_endSlot;            // slot of the short entry read
static int8_t   FAT_dirn;               // search direction
static uint8_t  FAT_found;              // search result flag
static uint16_t FAT_number;             // counter / highest number
static const char* FAT_text;            // name or prefix to look for
static uint32_t FAT_cl;                 // cluster to look for

// Character offsets of a long name entry
static const uint8_t FAT_lfnPos[13] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };

// Compare names (case-insensitive ASCII)
static int8_t FAT_strcmp(const char* a, const char* b) {
  char ca, cb;
  do {
    ca = FAT_upper(*a++);
    cb = FAT_upper(*b++);
    if(ca != cb) return (ca < cb) ? -1 : 1;
  } while(ca);
  return 0;
}

// Sort order: directories first, then by name
static int8_t FAT_compare(const FAT_entry* a, const FAT_entry* b) {
  uint8_t da = a->attr & FAT_ATTR_DIR;
  uint8_t db = b->attr & FAT_ATTR_DIR;
  if(da != db) return da ? -1 : 1;
  return FAT_strcmp(a->name, b->name);
}

// Check the extension of the short entry in the current slot against the filter
static uint8_t FAT_extOK(void) {
  const char* x = FAT_EXT_FILTER;
  uint8_t i;
  if(!*x) return 1;                             // no filter
  for(i = 8; i < 11; i++) {
    if(FAT_d[i] != (*x ? FAT_upper(*x++) : ' ')) return 0;
  }
  return 1;
}

// Slot callback: parse long names and short entries, call FAT_cb() for every entry
static uint8_t FAT_cbParse(void) {
  uint8_t* d = FAT_d;
  uint8_t  i, n, sum;
  uint16_t c, pos;
  char*    p;

  if(!d[0]) return 1;                           // end of directory
  if(d[0] == 0xE5) {                            // deleted entry
    FAT_lfnOK = 0;
    return 0;
  }

  // Long name entry: part n holds the characters (n-1)*13 .. n*13-1
  if((d[11] & 0x3F) == 0x0F) {
    n = d[0] & 0x1F;
    if(d[0] & 0x40) {                           // last part comes first
      FAT_fill((uint8_t*)FAT_scratch.name, 0, FAT_NAME_LEN);
      FAT_lfnSum  = d[13];
      FAT_lfnSlot = FAT_slot;
      FAT_lfnOK   = 1;
    }
    else if(!FAT_lfnOK || n != FAT_lfnNext || d[13] != FAT_lfnSum) n = 0;
    if(!n) {                                    // invalid part
      FAT_lfnOK = 0;
      return 0;
    }
    pos = (n - 1) * 13;
    for(i = 0; i < 13 && pos < FAT_NAME_LEN - 1; i++, pos++) {
      c = rd16(d + FAT_lfnPos[i]);
      if(c == 0xFFFF) c = 0;                    // padding after the end
      else if(c && (c < 0x20 || c > 0x7E)) c = '?';   // not displayable
      FAT_scratch.name[pos] = c;
    }
    FAT_lfnNext = n - 1;
    return 0;
  }

  // Short entry: use the long name if it belongs to this entry
  for(sum = 0, i = 0; i < 11; i++) sum = ((sum & 1) << 7) + (sum >> 1) + d[i];
  if(FAT_lfnOK && !FAT_lfnNext && FAT_lfnSum == sum && FAT_scratch.name[0]) {
    FAT_startSlot = FAT_lfnSlot;
  }
  else {
    // Build the 8.3 name (with the lowercase flags of Windows)
    p = FAT_scratch.name;
    for(i = 0; i < 11; i++) {
      char ch = d[i];
      if(i == 8) {
        if(d[8] == ' ') break;
        *p++ = '.';
      }
      if(ch == ' ') continue;
      if(!i && ch == 0x05) ch = 0xE5;
      if(ch >= 'A' && ch <= 'Z' && (d[12] & (i < 8 ? 0x08 : 0x10))) ch += 32;
      if(ch < 0x20 || ch > 0x7E) ch = '?';
      *p++ = ch;
    }
    *p = 0;
    FAT_startSlot = FAT_slot;
  }
  FAT_lfnOK = 0;
  FAT_endSlot = FAT_slot;

  FAT_scratch.attr    = d[11];
  FAT_scratch.cluster = ((uint32_t)rd16(d + 20) << 16) | rd16(d + 26);
  FAT_scratch.size    = rd32(d + 28);

  // Listed entries: directories and files with the extension of the filter,
  // no volume label, no hidden or system entries, no names starting with "."
  if(!FAT_all) {
    if(d[11] & 0x0E) return 0;
    if(FAT_scratch.name[0] == '.') return 0;
    if(!(d[11] & FAT_ATTR_DIR) && !FAT_extOK()) return 0;
  }
  return FAT_cb();
}

// Scan a directory and call cb() for every entry (all = 0: listed entries only).
// cb() returns 1 to stop the scan. Returns 1 on errors.
static uint8_t FAT_scan(uint32_t dir, uint8_t all, uint8_t (*cb)(void)) {
  FAT_cb    = cb;
  FAT_all   = all;
  FAT_lfnOK = 0;
  return FAT_walk(dir, FAT_cbParse) == 2;
}

// ===================================================================================
// Directory Functions
// ===================================================================================

// Callback: find the smallest entry (FAT_dirn > 0) or largest entry (< 0) that comes
// after/before the reference entry (no reference: smallest/largest of all)
static uint8_t FAT_cbStep(void) {
  if(FAT_ref && FAT_compare(&FAT_scratch, FAT_ref) * FAT_dirn <= 0) return 0;
  if(!FAT_found || FAT_compare(&FAT_scratch, &FAT_best) * FAT_dirn < 0) {
    FAT_copy(&FAT_best, &FAT_scratch, sizeof(FAT_entry));
    FAT_found = 1;
  }
  return 0;
}

// Get first listed entry of a directory, returns 1 if found
uint8_t FAT_first(uint32_t dir, FAT_entry* e) {
  FAT_ref = 0; FAT_dirn = 1; FAT_found = 0;
  if(FAT_scan(dir, 0, FAT_cbStep) || !FAT_found) return 0;
  FAT_copy(e, &FAT_best, sizeof(FAT_entry));
  return 1;
}

// Get next (d=1) or previous (d=-1) listed entry, wraps around, returns 1 if found
uint8_t FAT_step(uint32_t dir, FAT_entry* e, int8_t d) {
  FAT_ref = e; FAT_dirn = d; FAT_found = 0;
  if(FAT_scan(dir, 0, FAT_cbStep)) return 0;
  if(!FAT_found) {                              // wrap around
    FAT_ref = 0;
    if(FAT_scan(dir, 0, FAT_cbStep) || !FAT_found) return 0;
  }
  FAT_copy(e, &FAT_best, sizeof(FAT_entry));
  return 1;
}

// Callback: count entries
static uint8_t FAT_cbCount(void) {
  FAT_number++;
  return 0;
}

// Number of listed entries in a directory
uint16_t FAT_count(uint32_t dir) {
  FAT_number = 0;
  FAT_scan(dir, 0, FAT_cbCount);
  return FAT_number;
}

// Callback: count entries that come before the reference entry
static uint8_t FAT_cbIndex(void) {
  if(FAT_compare(&FAT_scratch, FAT_ref) < 0) FAT_number++;
  return 0;
}

// Position of an entry in the sorted list of a directory (0: first)
uint16_t FAT_index(uint32_t dir, const FAT_entry* e) {
  FAT_ref = e; FAT_number = 0;
  FAT_scan(dir, 0, FAT_cbIndex);
  return FAT_number;
}

// Callback: compare names
static uint8_t FAT_cbFind(void) {
  if(FAT_strcmp(FAT_scratch.name, FAT_text)) return 0;
  FAT_found = 1;
  return 1;
}

// Find an entry by name (any entry), returns 1 if found
uint8_t FAT_find(uint32_t dir, const char* name, FAT_entry* e) {
  FAT_text = name; FAT_found = 0;
  if(FAT_scan(dir, 1, FAT_cbFind) || !FAT_found) return 0;
  if(e) FAT_copy(e, &FAT_scratch, sizeof(FAT_entry));
  return 1;
}

// Callback: compare the first cluster
static uint8_t FAT_cbCluster(void) {
  if(FAT_scratch.cluster != FAT_cl) return 0;
  FAT_found = 1;
  return 1;
}

// Find a listed entry by its first cluster (e.g. a subdirectory), returns 1 if found
uint8_t FAT_findCluster(uint32_t dir, uint32_t cluster, FAT_entry* e) {
  FAT_cl = cluster; FAT_found = 0;
  if(FAT_scan(dir, 0, FAT_cbCluster) || !FAT_found) return 0;
  FAT_copy(e, &FAT_scratch, sizeof(FAT_entry));
  return 1;
}

// Callback: highest number of the files named <prefix>nnnn.*
static uint8_t FAT_cbNumber(void) {
  const char* p = FAT_text;
  const char* n = FAT_scratch.name;
  uint16_t v = 0;
  uint8_t  i;
  if(FAT_scratch.attr & FAT_ATTR_DIR) return 0;
  while(*p) {
    if(FAT_upper(*n++) != FAT_upper(*p++)) return 0;
  }
  for(i = 0; i < 4; i++, n++) {
    if(*n < '0' || *n > '9') return 0;
    v = v * 10 + (*n - '0');
  }
  if(*n && *n != '.') return 0;
  if(v > FAT_number) FAT_number = v;
  return 0;
}

// Highest number n of the files named <prefix>nnnn.* (0: none)
uint16_t FAT_lastNumber(uint32_t dir, const char* prefix) {
  FAT_text = prefix; FAT_number = 0;
  FAT_scan(dir, 1, FAT_cbNumber);
  return FAT_number;
}

// Slot callback: find a free slot
static uint8_t FAT_cbFree(void) {
  return !FAT_d[0] || FAT_d[0] == 0xE5;
}

// Find a free slot in a directory (extends the directory if needed). On success the
// sector of the slot is in the buffer, FAT_slotSector/FAT_slotOffset point to it.
static uint8_t FAT_freeSlot(uint32_t dir) {
  uint32_t cl;
  uint8_t  r = FAT_walk(dir, FAT_cbFree);
  if(r != 1) return r;                          // found (0) or error (2)

  // Directory is full: append a new cluster (not possible for the FAT16 root)
  if(!FAT_lastCl) return 1;
  cl = FAT_alloc(FAT_lastCl);
  if(!cl || FAT_clearCluster(cl)) return 1;
  FAT_slotSector = FAT_lba(cl);
  FAT_slotOffset = 0;
  return 0;                                     // buffer holds the cleared sector
}

// Fill a directory entry with an 8.3 name ("NAME.EXT")
static void FAT_fillEntry(uint8_t* d, const char* name, uint8_t attr, uint32_t cl) {
  uint8_t i;
  FAT_fill(d, 0, 32);
  FAT_fill(d, ' ', 11);
  if(*name == '.') {                            // "." and ".."
    d[0] = '.';
    if(name[1] == '.') d[1] = '.';
  }
  else {
    for(i = 0; *name && *name != '.'; name++) { // name
      if(i < 8) d[i++] = FAT_upper(*name);
    }
    if(*name == '.') name++;
    for(i = 8; *name && i < 11; name++) {       // extension
      d[i++] = FAT_upper(*name);
    }
  }
  d[11] = attr;
  wr16(d + 14, FAT_TIME);                       // creation time
  wr16(d + 16, FAT_DATE);                       // creation date
  wr16(d + 18, FAT_DATE);                       // last access date
  wr16(d + 20, cl >> 16);                       // first cluster (high)
  wr16(d + 22, FAT_TIME);                       // write time
  wr16(d + 24, FAT_DATE);                       // write date
  wr16(d + 26, cl);                             // first cluster (low)
}

// Create a new entry in a directory, returns 0 if successful
static uint8_t FAT_newEntry(uint32_t dir, const char* name, uint8_t attr, uint32_t cl) {
  if(FAT_freeSlot(dir)) return 1;
  FAT_fillEntry(FAT_buffer + FAT_slotOffset, name, attr, cl);
  return SD_write(FAT_slotSector, FAT_buffer);
}

// Create a directory, returns its first cluster (0 on errors)
uint32_t FAT_mkdir(uint32_t dir, const char* name) {
  FAT_entry* e = &FAT_scratch;
  uint32_t   cl;

  // The name already exists: ok if it is a directory
  if(FAT_find(dir, name, 0)) return (e->attr & FAT_ATTR_DIR) ? e->cluster : 0;
  if(!FAT.type) return 0;

  // Allocate and clear the cluster, then write "." and ".."
  cl = FAT_alloc(0);
  if(!cl || FAT_clearCluster(cl)) return 0;
  FAT_fillEntry(FAT_buffer,      ".",  FAT_ATTR_DIR, cl);
  FAT_fillEntry(FAT_buffer + 32, "..", FAT_ATTR_DIR, dir);
  if(SD_write(FAT_lba(cl), FAT_buffer)) return 0;

  // Entry in the parent directory
  if(FAT_newEntry(dir, name, FAT_ATTR_DIR, cl)) return 0;
  return cl;
}

// Slot callback: mark the slots of the entry found as deleted
static uint8_t FAT_cbErase(void) {
  if(FAT_slot > FAT_endSlot) return 1;
  if(FAT_slot >= FAT_startSlot) {
    FAT_d[0]  = 0xE5;
    FAT_dirty = 1;
  }
  return 0;
}

// Delete a file, returns 0 if successful
uint8_t FAT_delete(uint32_t dir, const char* name) {
  uint32_t cl;
  if(!FAT_find(dir, name, 0)) return 1;         // not found
  if(FAT_scratch.attr & (FAT_ATTR_DIR | 0x08)) return 2;  // directory or volume label
  cl = FAT_scratch.cluster;
  if(FAT_walk(dir, FAT_cbErase) == 2) return 3; // remove entry and long name
  return FAT_freeChain(cl) ? 3 : 0;             // free the clusters
}

// ===================================================================================
// File Functions
// ===================================================================================

// Open the file of an entry for reading
void FAT_open(FAT_file* f, const FAT_entry* e) {
  f->first  = f->cluster = e->cluster;
  f->size   = e->size;
  f->pos    = 0;
  f->sector = 0;
}

// Read the next sector into FAT_buffer, returns the number of valid bytes
uint16_t FAT_read(FAT_file* f) {
  uint32_t left;
  if(f->pos >= f->size || !f->cluster) return 0;
  if(f->sector == FAT.spc) {                    // next cluster
    f->cluster = FAT_next(f->cluster);
    f->sector  = 0;
    if(!f->cluster) return 0;
  }
  if(SD_read(FAT_lba(f->cluster) + f->sector, FAT_buffer)) return 0;
  f->sector++;
  left = f->size - f->pos;
  if(left > 512) left = 512;
  f->pos += left;
  return left;
}

// Create a new empty file, returns 0 if successful
uint8_t FAT_create(FAT_file* f, uint32_t dir, const char* name) {
  if(FAT_find(dir, name, 0)) return 1;          // name already exists
  if(FAT_newEntry(dir, name, 0x20, 0)) return 2;      // archive attribute
  f->first  = f->cluster = 0;
  f->size   = f->pos = 0;
  f->sector = 0;
  f->entrySector = FAT_slotSector;
  f->entryOffset = FAT_slotOffset;
  return 0;
}

// Start writing the next sector of a file, returns 0 if successful
static uint8_t FAT_sectorStart(FAT_file* f) {
  uint32_t cl;
  if(!f->first || f->sector == FAT.spc) {       // a new cluster is needed
    cl = FAT_alloc(f->first ? f->cluster : 0);
    if(!cl) return 1;
    if(!f->first) f->first = cl;
    f->cluster = cl;
    f->sector  = 0;
  }
  return SD_writeStart(FAT_lba(f->cluster) + f->sector);
}

// Finish writing the sector, returns 0 if successful
static uint8_t FAT_sectorStop(FAT_file* f) {
  f->sector++;
  return SD_writeStop();
}

// Append bytes to a file, returns 0 if successful
uint8_t FAT_write(FAT_file* f, const uint8_t* buf, uint16_t len) {
  uint16_t n;
  while(len) {
    n = 512 - ((uint16_t)f->pos & 511);         // bytes left in the sector
    if(n == 512 && FAT_sectorStart(f)) return 1;
    if(n > len) n = len;
    SD_writeBytes(buf, n);
    buf += n;
    len -= n;
    f->pos += n;
    if(!((uint16_t)f->pos & 511) && FAT_sectorStop(f)) return 1;
  }
  return 0;
}

// Finish writing and store the file size, returns 0 if successful
uint8_t FAT_close(FAT_file* f) {
  uint8_t* d = FAT_buffer + f->entryOffset;
  uint8_t  zero = 0;

  // Fill the rest of the last sector with zeros
  f->size = f->pos;
  if((uint16_t)f->pos & 511) {
    while((uint16_t)f->pos & 511) {
      SD_writeBytes(&zero, 1);
      f->pos++;
    }
    f->pos = f->size;
    if(FAT_sectorStop(f)) return 1;
  }

  // Store first cluster and size in the directory entry
  if(SD_read(f->entrySector, FAT_buffer)) return 1;
  wr16(d + 20, f->first >> 16);
  wr16(d + 26, f->first);
  wr32(d + 28, f->size);
  return SD_write(f->entrySector, FAT_buffer);
}

// Overwrite bytes in the first sector of a closed file, returns 0 if successful
uint8_t FAT_patch(FAT_file* f, uint16_t offset, const uint8_t* data, uint16_t len) {
  uint32_t lba;
  if(!f->first) return 1;
  lba = FAT_lba(f->first);
  if(SD_read(lba, FAT_buffer)) return 1;
  FAT_copy(FAT_buffer + offset, data, len);
  return SD_write(lba, FAT_buffer);
}
