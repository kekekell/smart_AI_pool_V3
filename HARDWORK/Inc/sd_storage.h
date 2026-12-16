#ifndef SD_STORAGE_H
#define SD_STORAGE_H

#include <stdint.h>
#include "Data_mit.h"
#include "save_config.h"
#include "dcmi_ov2640.h"

#define SD_LOG_START_SECTOR     10000
#define SD_LOG_DATA_START        10001
#define SD_LOG_DATA_END          50000
#define SD_LOG_MAX_SECTORS       (SD_LOG_DATA_END - SD_LOG_DATA_START)
#define SD_CONFIG_SECTOR         5000
#define SD_CONFIG_BACKUP_SECTOR  5001
#define SD_JOURNAL_SECTOR        5002
#define SD_LOG_META_BACKUP       10003

/* ---- 图片存储 ---- */
#define SD_IMAGE_START_SECTOR   60000
#define SD_IMAGE_MAX_SLOTS      500
#define SD_IMAGE_DATA_SECTORS   300
#define SD_IMAGE_SLOT_SECTORS   (1 + SD_IMAGE_DATA_SECTORS)
#define SD_IMAGE_TOTAL_SECTORS  (SD_IMAGE_MAX_SLOTS * SD_IMAGE_SLOT_SECTORS)

#define IMAGE_META_MAGIC        0x494D4701

/* 导航命令 */
#define IMG_CMD_NEXT    1
#define IMG_CMD_PREV    2

#define LOG_MAGIC       0x4C4F4702
#define RECORD_MAGIC    0xBEEF
#define BOOT_MARKER_MAGIC  0xDA7A
#define CONFIG_MAGIC    0x5A5AA5A5
#define RECORDS_PER_SECTOR  16
#define SD_SECTOR_SIZE      512
#define SD_TIMEOUT_MS       5000

#define JOURNAL_META_MAGIC   0x4A4E4C01
#define MAX_JOURNAL_SLOTS    40

#pragma pack(push, 1)
typedef struct {
    uint16_t magic;
    uint8_t  year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
    float    temp;
    float    zhuodu;
    float    TDS;
    float    PH;
    float    yewei;
    float    waterspeed;
} log_record_t;

typedef struct {
    uint32_t magic;
    uint32_t write_sector;
    uint16_t write_offset;
    uint32_t total_entries;
    uint32_t start_sector;
    uint16_t start_offset;
    uint8_t  initialized;
    uint8_t  reserved[43];
} log_meta_t;

typedef struct {
    uint32_t magic;
    uint32_t slot_index;
    uint32_t sequence;
    uint8_t  year, month, day;
    uint8_t  hour, minute, second;
    uint16_t width, height;
    uint8_t  reserved[490];
} image_meta_t;

typedef struct {
    uint32_t magic;
    uint32_t journal_count;
    uint32_t start_sector[MAX_JOURNAL_SLOTS];
    uint16_t start_offset[MAX_JOURNAL_SLOTS];
    uint8_t  year[MAX_JOURNAL_SLOTS];
    uint8_t  month[MAX_JOURNAL_SLOTS];
    uint8_t  day[MAX_JOURNAL_SLOTS];
    uint8_t  reserved[70];
} journal_meta_t;

#pragma pack(pop)

int  SD_Storage_Init(void);
uint8_t SD_Storage_IsReady(void);

int  Log_Write(const waterdata *wd, const timedata *td);
char* Log_Read(uint32_t max_bytes, uint32_t *out_len);
int  Log_GetEntryCount(void);
char* Log_ReadLastN(uint32_t n, uint32_t *out_len);
char* Log_ReadPage(uint32_t page, uint32_t page_size, uint32_t *out_len);
int  Log_WriteBootMarker(void);
int  Log_IsBootMarkerValid(void);
char* Log_ReadCurrentBoot(uint32_t max_lines, uint32_t *out_len);

int  Config_Save(const SaveData_t *data);
int  Config_Load(SaveData_t *data);

int  sd_read_sectors(uint32_t sector, uint32_t count, uint8_t *buf);
int  sd_write_sectors(uint32_t sector, uint32_t count, const uint8_t *buf);

int  SD_Save_Image(const uint16_t *pixels, int width, int height, const timedata *td);
int  SD_Load_Image(uint32_t slot, uint16_t *pixels);
int  SD_Get_ImageMeta(uint32_t slot, image_meta_t *out_meta);
int  SD_Get_ImageCount(void);
uint32_t SD_Get_LastSequence(void);
int  SD_Init_ImageStorage(void);

int  SD_Init_Journal(void);
char* Log_Read_By_Journal(uint32_t journal_idx, uint32_t max_bytes, uint32_t *out_len);
int  SD_Get_JournalCount(void);
int  SD_Get_JournalInfo(uint32_t idx, journal_time_info_t *info);

#endif
