#include "sd_storage.h"
#include "main.h"
#include "cmsis_os2.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

extern SD_HandleTypeDef hsd1;
extern RTC_HandleTypeDef hrtc;

static log_meta_t g_meta;
static int boot_marker_valid = 0;
static uint32_t boot_start_sector = 0;
static uint16_t boot_start_offset = 0;
static uint8_t g_sd_ready = 0;
static osMutexId_t g_sd_mutex = NULL;

static int sd_wait_ready(uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();
    while (HAL_SD_GetCardState(&hsd1) != HAL_SD_CARD_TRANSFER) {
        if (HAL_GetTick() - start >= timeout_ms) {
            return -1;
        }
    }
    return 0;
}

static int sd_check_ready(void)
{
    return sd_wait_ready(SD_TIMEOUT_MS);
}

int sd_read_sectors(uint32_t sector, uint32_t count, uint8_t *buf)
{
    if (!g_sd_ready || sd_wait_ready(SD_TIMEOUT_MS) != 0) return -1;
    if (g_sd_mutex) osMutexAcquire(g_sd_mutex, osWaitForever);
    int ret = -2;
    for (int att = 0; att < 3; att++) {
        if (HAL_SD_ReadBlocks(&hsd1, buf, sector, count, SD_TIMEOUT_MS) == HAL_OK) {
            if (sd_wait_ready(100) == 0) { ret = 0; break; }
        }
        osDelay(5);
    }
    if (ret != 0 && sd_wait_ready(SD_TIMEOUT_MS) != 0) ret = -3;
    if (g_sd_mutex) osMutexRelease(g_sd_mutex);
    return ret;
}

int sd_write_sectors(uint32_t sector, uint32_t count, const uint8_t *buf)
{
    if (!g_sd_ready || sd_wait_ready(SD_TIMEOUT_MS) != 0) return -1;
    if (g_sd_mutex) osMutexAcquire(g_sd_mutex, osWaitForever);
    int ret = -2;
    for (int att = 0; att < 3; att++) {
        if (HAL_SD_WriteBlocks(&hsd1, (uint8_t *)buf, sector, count, SD_TIMEOUT_MS) == HAL_OK) {
            if (sd_wait_ready(100) == 0) { ret = 0; break; }
        }
        osDelay(5);
    }
    if (ret != 0 && sd_wait_ready(SD_TIMEOUT_MS) != 0) ret = -3;
    if (g_sd_mutex) osMutexRelease(g_sd_mutex);
    return ret;
}

static int log_save_meta(void)
{
    uint8_t buf[SD_SECTOR_SIZE];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, &g_meta, sizeof(log_meta_t));
    int r1 = sd_write_sectors(SD_LOG_START_SECTOR, 1, buf);
    int r2 = sd_write_sectors(SD_LOG_META_BACKUP, 1, buf);
    return (r1 == 0 || r2 == 0) ? 0 : -1;
}

static int log_load_meta(void)
{
    uint8_t buf[SD_SECTOR_SIZE];
    int loaded = 0;
    if (sd_read_sectors(SD_LOG_START_SECTOR, 1, buf) == 0) {
        memcpy(&g_meta, buf, sizeof(log_meta_t));
        if (g_meta.magic == LOG_MAGIC) loaded = 1;
    }
    if (!loaded && sd_read_sectors(SD_LOG_META_BACKUP, 1, buf) == 0) {
        memcpy(&g_meta, buf, sizeof(log_meta_t));
        if (g_meta.magic == LOG_MAGIC) loaded = 1;
    }
    if (!loaded) {
        memset(&g_meta, 0, sizeof(g_meta));
        g_meta.magic = LOG_MAGIC;
        g_meta.write_sector = SD_LOG_DATA_START;
        g_meta.write_offset = 0;
        g_meta.start_sector = SD_LOG_DATA_START;
        g_meta.start_offset = 0;
        g_meta.initialized = 1;
        log_save_meta();
    }
    uint32_t *p_boot = (uint32_t*)&g_meta.reserved[0];
    (*p_boot)++;
    log_save_meta();
    return 0;
}

int SD_Storage_Init(void)
{
    g_sd_ready = 0;

    if (HAL_SD_GetCardState(&hsd1) == HAL_SD_CARD_TRANSFER) {
        g_sd_ready = 1;
    } else if (HAL_SD_GetCardState(&hsd1) == HAL_SD_CARD_ERROR) {
        HAL_SD_Init(&hsd1);
        if (HAL_SD_GetCardState(&hsd1) == HAL_SD_CARD_TRANSFER) {
            g_sd_ready = 1;
        }
    } else {
        uint8_t retry = 50;
        while (retry--) {
            if (HAL_SD_GetCardState(&hsd1) == HAL_SD_CARD_TRANSFER) {
                g_sd_ready = 1;
                break;
            }
            HAL_Delay(20);
        }
    }

    if (!g_sd_ready) return -1;

    g_sd_mutex = osMutexNew(NULL);

    if (log_load_meta() != 0) return -2;

    SD_Init_ImageStorage();

    return 0;
}

uint8_t SD_Storage_IsReady(void)
{
    return g_sd_ready;
}

int Log_Write(const waterdata *wd, const timedata *td)
{
    if (!g_sd_ready || !wd || !td) return -1;

    log_record_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.magic  = RECORD_MAGIC;
    rec.year   = td->year;
    rec.month  = td->month;
    rec.day    = td->day;
    rec.hour   = td->hour;
    rec.minute = td->minute;
    rec.second = td->second;
    rec.temp   = wd->temp;
    rec.zhuodu = wd->zhuodu;
    rec.TDS    = wd->TDS;
    rec.PH     = wd->PH;
    rec.yewei  = wd->yewei;
    rec.waterspeed = wd->waterspeed;

    uint8_t sector_buf[SD_SECTOR_SIZE];

    if (sd_read_sectors(g_meta.write_sector, 1, sector_buf) != 0)
        return -2;

    memcpy(sector_buf + g_meta.write_offset, &rec, sizeof(log_record_t));

    if (sd_write_sectors(g_meta.write_sector, 1, sector_buf) != 0)
        return -3;

    g_meta.write_offset += sizeof(log_record_t);
    g_meta.total_entries++;

    if (g_meta.write_offset >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
        g_meta.write_offset = 0;
        g_meta.write_sector++;
        if (g_meta.write_sector > SD_LOG_DATA_END) {
            g_meta.write_sector = SD_LOG_DATA_START;
        }
    }

    if (g_meta.total_entries > (uint32_t)SD_LOG_MAX_SECTORS * RECORDS_PER_SECTOR) {
        g_meta.total_entries = (uint32_t)SD_LOG_MAX_SECTORS * RECORDS_PER_SECTOR;
        g_meta.start_offset += sizeof(log_record_t);
        if (g_meta.start_offset >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            g_meta.start_offset = 0;
            g_meta.start_sector++;
            if (g_meta.start_sector > SD_LOG_DATA_END)
                g_meta.start_sector = SD_LOG_DATA_START;
        }
    }

    log_save_meta();
    return 0;
}

int Log_WriteBootMarker(void)
{
    if (!g_sd_ready || !g_meta.initialized) return -1;

    uint32_t *p_boot = (uint32_t*)&g_meta.reserved[0];

    boot_start_sector = g_meta.write_sector;
    boot_start_offset = g_meta.write_offset;

    log_record_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.magic = BOOT_MARKER_MAGIC;
    rec.temp = (float)(*p_boot);

    uint8_t sector_buf[SD_SECTOR_SIZE];
    if (sd_read_sectors(g_meta.write_sector, 1, sector_buf) != 0) return -1;
    memcpy(sector_buf + g_meta.write_offset, &rec, sizeof(log_record_t));
    if (sd_write_sectors(g_meta.write_sector, 1, sector_buf) != 0) return -1;

    boot_marker_valid = 1;

    g_meta.write_offset += sizeof(log_record_t);
    g_meta.total_entries++;

    if (g_meta.write_offset >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
        g_meta.write_offset = 0;
        g_meta.write_sector++;
        if (g_meta.write_sector > SD_LOG_DATA_END) {
            g_meta.write_sector = SD_LOG_DATA_START;
        }
    }

    if (g_meta.total_entries > (uint32_t)SD_LOG_MAX_SECTORS * RECORDS_PER_SECTOR) {
        g_meta.total_entries = (uint32_t)SD_LOG_MAX_SECTORS * RECORDS_PER_SECTOR;
        g_meta.start_offset += sizeof(log_record_t);
        if (g_meta.start_offset >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            g_meta.start_offset = 0;
            g_meta.start_sector++;
            if (g_meta.start_sector > SD_LOG_DATA_END)
                g_meta.start_sector = SD_LOG_DATA_START;
        }
    }

    log_save_meta();
    return 0;
}

int Log_IsBootMarkerValid(void)
{
    return boot_marker_valid;
}

int Log_GetEntryCount(void)
{
    return (int)g_meta.total_entries;
}

char* Log_Read(uint32_t max_bytes, uint32_t *out_len)
{
    if (!g_sd_ready || !g_meta.initialized || g_meta.total_entries == 0) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t entries_to_read = g_meta.total_entries;
    uint32_t max_entries = max_bytes / 100;
    if (max_entries > 4096) max_entries = 4096;
    if (entries_to_read > max_entries) entries_to_read = max_entries;

    char* text_buf = (char*)malloc(entries_to_read * 100 + 1);
    if (!text_buf) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t sector = g_meta.start_sector;
    uint16_t offset = g_meta.start_offset;
    uint32_t text_pos = 0;

    for (uint32_t i = 0; i < entries_to_read; i++) {
        uint8_t sector_buf[SD_SECTOR_SIZE];
        if (sd_read_sectors(sector, 1, sector_buf) != 0) {
            free(text_buf);
            if (out_len) *out_len = 0;
            return NULL;
        }

        log_record_t rec;
        memcpy(&rec, sector_buf + offset, sizeof(log_record_t));

        if (rec.magic == RECORD_MAGIC
            && rec.month >= 1 && rec.month <= 12
            && rec.day >= 1 && rec.day <= 31
            && rec.hour <= 23
            && rec.minute <= 59
            && rec.second <= 59) {
            int t_i = (int)rec.temp;
            int t_d = abs((int)(rec.temp * 10.0f) % 10);
            int z_i = (int)rec.zhuodu;
            int z_d = abs((int)(rec.zhuodu * 10.0f) % 10);
            int td_i = (int)rec.TDS;
            int td_d = abs((int)(rec.TDS * 10.0f) % 10);
            int ph_i = (int)rec.PH;
            int ph_d = abs((int)(rec.PH * 10.0f) % 10);
            int n = snprintf(text_buf + text_pos, 100,
                "%04d-%02d-%02d %02d:%02d:%02d  temp=%d.%d,zhuodu=%d.%d,TDS=%d.%d,PH=%d.%d,yewei=%d\n",
                2000 + rec.year, rec.month, rec.day,
                rec.hour, rec.minute, rec.second,
                t_i, t_d, z_i, z_d, td_i, td_d, ph_i, ph_d,
                (int)rec.yewei);
            if (n > 0 && n < 100) text_pos += n;
        }

        offset += sizeof(log_record_t);
        if (offset >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            offset = 0;
            sector++;
            if (sector > SD_LOG_DATA_END) sector = SD_LOG_DATA_START;
        }
    }

    text_buf[text_pos] = '\0';
    if (out_len) *out_len = text_pos;
    return text_buf;
}

int Config_Save(const SaveData_t *data)
{
    if (!g_sd_ready || !data) return -1;

    uint8_t buf[SD_SECTOR_SIZE];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, data, sizeof(SaveData_t));

    if (sd_write_sectors(SD_CONFIG_SECTOR, 1, buf) != 0)
        return -2;
    if (sd_write_sectors(SD_CONFIG_BACKUP_SECTOR, 1, buf) != 0)
        return -3;

    return 0;
}

int Config_Load(SaveData_t *data)
{
    if (!g_sd_ready || !data) return -1;

    uint8_t buf[SD_SECTOR_SIZE];
    memset(data, 0, sizeof(SaveData_t));

    if (sd_read_sectors(SD_CONFIG_SECTOR, 1, buf) == 0) {
        SaveData_t tmp;
        memcpy(&tmp, buf, sizeof(SaveData_t));
        if (tmp.magic == CONFIG_MAGIC) {
            memcpy(data, &tmp, sizeof(SaveData_t));
            return 0;
        }
    }

    if (sd_read_sectors(SD_CONFIG_BACKUP_SECTOR, 1, buf) == 0) {
        SaveData_t tmp;
        memcpy(&tmp, buf, sizeof(SaveData_t));
        if (tmp.magic == CONFIG_MAGIC) {
            memcpy(data, &tmp, sizeof(SaveData_t));
            return 0;
        }
    }

    return -2;
}

/* ================================================================
 * 图片存储 (循环 500 �? 320x240 RGB565)
 * ================================================================ */

static uint32_t g_img_sequence = 0;
static int32_t  g_img_count = 0;

int SD_Init_ImageStorage(void)
{
    if (!g_sd_ready) return -1;

    uint32_t max_seq = 0;
    int32_t count = 0;
    uint8_t meta_buf[SD_SECTOR_SIZE];

    for (uint32_t slot = 0; slot < SD_IMAGE_MAX_SLOTS; slot++) {
        uint32_t meta_sector = SD_IMAGE_START_SECTOR + slot * SD_IMAGE_SLOT_SECTORS;
        if (sd_read_sectors(meta_sector, 1, meta_buf) != 0)
            continue;
        image_meta_t *m = (image_meta_t *)meta_buf;
        if (m->magic != IMAGE_META_MAGIC)
            continue;
        count++;
        if (m->sequence > max_seq)
            max_seq = m->sequence;
    }

    g_img_sequence = max_seq > 0 ? max_seq + 1 : 0;
    g_img_count = count;
    return 0;
}

int SD_Save_Image(const uint16_t *pixels, int width, int height, const timedata *td)
{
    if (!g_sd_ready || !pixels || !td) return -1;
    if (width != 320 || height != 240) return -4;

    uint32_t slot = g_img_sequence % SD_IMAGE_MAX_SLOTS;
    uint32_t meta_sector = SD_IMAGE_START_SECTOR + slot * SD_IMAGE_SLOT_SECTORS;
    uint32_t data_sector = meta_sector + 1;
    uint32_t total_bytes = width * height * 2;

    uint8_t meta_buf[SD_SECTOR_SIZE];
    memset(meta_buf, 0, sizeof(meta_buf));
    image_meta_t *m = (image_meta_t *)meta_buf;
    m->magic      = IMAGE_META_MAGIC;
    m->slot_index = slot;
    m->sequence   = g_img_sequence;
    m->year   = td->year;
    m->month  = td->month;
    m->day    = td->day;
    m->hour   = td->hour;
    m->minute = td->minute;
    m->second = td->second;
    m->width  = (uint16_t)width;
    m->height = (uint16_t)height;

    if (sd_write_sectors(meta_sector, 1, meta_buf) != 0)
        return -2;

    SCB_CleanInvalidateDCache_by_Addr((uint32_t *)pixels, total_bytes);

    if (sd_write_sectors(data_sector, SD_IMAGE_DATA_SECTORS, (const uint8_t *)pixels) != 0)
        return -3;

    g_img_sequence++;
    if (g_img_count < SD_IMAGE_MAX_SLOTS) g_img_count++;
    return 0;
}

int SD_Load_Image(uint32_t slot, uint16_t *pixels)
{
    if (!g_sd_ready || !pixels) return -1;
    if (slot >= SD_IMAGE_MAX_SLOTS) return -4;

    uint32_t meta_sector = SD_IMAGE_START_SECTOR + slot * SD_IMAGE_SLOT_SECTORS;
    uint32_t data_sector = meta_sector + 1;

    uint8_t meta_buf[SD_SECTOR_SIZE];
    if (sd_read_sectors(meta_sector, 1, meta_buf) != 0)
        return -2;

    image_meta_t *m = (image_meta_t *)meta_buf;
    if (m->magic != IMAGE_META_MAGIC)
        return -3;

    uint32_t total_bytes = m->width * m->height * 2;
    uint32_t data_sectors = (total_bytes + SD_SECTOR_SIZE - 1) / SD_SECTOR_SIZE;

    if (sd_read_sectors(data_sector, data_sectors, (uint8_t *)pixels) != 0)
        return -5;

    SCB_InvalidateDCache_by_Addr((uint32_t *)pixels, total_bytes);

    return (int)slot;
}

int SD_Get_ImageMeta(uint32_t slot, image_meta_t *out_meta)
{
    if (!g_sd_ready || !out_meta) return -1;
    if (slot >= SD_IMAGE_MAX_SLOTS) return -4;

    uint32_t meta_sector = SD_IMAGE_START_SECTOR + slot * SD_IMAGE_SLOT_SECTORS;
    uint8_t meta_buf[SD_SECTOR_SIZE];

    if (sd_read_sectors(meta_sector, 1, meta_buf) != 0)
        return -2;

    memcpy(out_meta, meta_buf, sizeof(image_meta_t));
    if (out_meta->magic != IMAGE_META_MAGIC)
        return -3;

    return 0;
}

int SD_Get_ImageCount(void)
{
    if (!g_sd_ready) return 0;
    return (int)g_img_count;
}

uint32_t SD_Get_LastSequence(void)
{
    return g_img_sequence;
}

/* ================================================================
 * 日记管理 (每次开�?= 1 个日�? 最�?40 �?
 * ================================================================ */

static journal_meta_t g_jmeta;
static int32_t g_journal_cached_count = 0;

static int journal_save_meta(void)
{
    uint8_t buf[SD_SECTOR_SIZE];
    memset(buf, 0, sizeof(buf));
    memcpy(buf, &g_jmeta, sizeof(g_jmeta));
    return sd_write_sectors(SD_JOURNAL_SECTOR, 1, buf);
}

static int journal_load_meta(void)
{
    uint8_t buf[SD_SECTOR_SIZE];
    if (sd_read_sectors(SD_JOURNAL_SECTOR, 1, buf) != 0)
        return -1;
    memcpy(&g_jmeta, buf, sizeof(g_jmeta));
    if (g_jmeta.magic != JOURNAL_META_MAGIC) {
        memset(&g_jmeta, 0, sizeof(g_jmeta));
        g_jmeta.magic = JOURNAL_META_MAGIC;
        g_jmeta.journal_count = 0;
        journal_save_meta();
    }
    return 0;
}

int SD_Init_Journal(void)
{
    if (!g_sd_ready) return -1;

    if (journal_load_meta() != 0)
        return -2;

    if (g_jmeta.journal_count >= MAX_JOURNAL_SLOTS) {
        g_journal_cached_count = MAX_JOURNAL_SLOTS;
        return 0;
    }

    uint32_t idx = g_jmeta.journal_count;

    RTC_DateTypeDef sDate;
    RTC_TimeTypeDef sTime;
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    g_jmeta.start_sector[idx] = g_meta.write_sector;
    g_jmeta.start_offset[idx] = g_meta.write_offset;
    g_jmeta.year[idx]  = sDate.Year;
    g_jmeta.month[idx] = sDate.Month;
    g_jmeta.day[idx]   = sDate.Date;
    g_jmeta.journal_count++;

    journal_save_meta();
    g_journal_cached_count = (int32_t)g_jmeta.journal_count;

    return 0;
}

int SD_Get_JournalCount(void)
{
    return g_journal_cached_count;
}

int SD_Get_JournalInfo(uint32_t idx, journal_time_info_t *info)
{
    if (!info) return -1;
    if (idx >= g_jmeta.journal_count) return -2;

    info->journal_num = idx + 1;
    info->year  = g_jmeta.year[idx];
    info->month = g_jmeta.month[idx];
    info->day   = g_jmeta.day[idx];
    info->valid  = 1;
    return 0;
}

char* Log_Read_By_Journal(uint32_t journal_idx, uint32_t max_bytes, uint32_t *out_len)
{
    if (!g_sd_ready || journal_idx >= g_jmeta.journal_count) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t start_sec = g_jmeta.start_sector[journal_idx];
    uint16_t start_off = g_jmeta.start_offset[journal_idx];

    uint32_t end_sec, end_off;
    if (journal_idx + 1 < g_jmeta.journal_count) {
        end_sec = g_jmeta.start_sector[journal_idx + 1];
        end_off = g_jmeta.start_offset[journal_idx + 1];
    } else {
        end_sec = g_meta.write_sector;
        end_off = g_meta.write_offset;
    }

    uint32_t max_entries = max_bytes / 100;
    if (max_entries > 4096) max_entries = 4096;

    uint32_t total_entries = 0;
    {
        uint32_t sec = start_sec;
        uint16_t off = start_off;
        while (sec != end_sec || off != end_off) {
            total_entries++;
            off += sizeof(log_record_t);
            if (off >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
                off = 0;
                sec++;
                if (sec > SD_LOG_DATA_END) sec = SD_LOG_DATA_START;
            }
        }
    }

    uint32_t read_entries = (total_entries < max_entries) ? total_entries : max_entries;
    char* text_buf = (char*)malloc(read_entries * 100 + 1);
    if (!text_buf) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t sec = start_sec;
    uint16_t off = start_off;
    uint32_t text_pos = 0;

    for (uint32_t i = 0; i < read_entries; i++) {
        uint8_t sector_buf[SD_SECTOR_SIZE];
        if (sd_read_sectors(sec, 1, sector_buf) != 0) {
            free(text_buf);
            if (out_len) *out_len = 0;
            return NULL;
        }

        log_record_t rec;
        memcpy(&rec, sector_buf + off, sizeof(log_record_t));

        if (rec.magic == RECORD_MAGIC
            && rec.month >= 1 && rec.month <= 12
            && rec.day >= 1 && rec.day <= 31
            && rec.hour <= 23
            && rec.minute <= 59
            && rec.second <= 59) {
            int t_i = (int)rec.temp;
            int t_d = abs((int)(rec.temp * 10.0f) % 10);
            int z_i = (int)rec.zhuodu;
            int z_d = abs((int)(rec.zhuodu * 10.0f) % 10);
            int td_i = (int)rec.TDS;
            int td_d = abs((int)(rec.TDS * 10.0f) % 10);
            int ph_i = (int)rec.PH;
            int ph_d = abs((int)(rec.PH * 10.0f) % 10);
            int n = snprintf(text_buf + text_pos, 100,
                "%04d-%02d-%02d %02d:%02d:%02d  temp=%d.%d,zhuodu=%d.%d,TDS=%d.%d,PH=%d.%d,yewei=%d\n",
                2000 + rec.year, rec.month, rec.day,
                rec.hour, rec.minute, rec.second,
                t_i, t_d, z_i, z_d, td_i, td_d, ph_i, ph_d,
                (int)rec.yewei);
            if (n > 0 && n < 100) text_pos += n;
        }

        off += sizeof(log_record_t);
        if (off >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            off = 0;
            sec++;
            if (sec > SD_LOG_DATA_END) sec = SD_LOG_DATA_START;
        }
    }

    text_buf[text_pos] = '\0';
    if (out_len) *out_len = text_pos;
    return text_buf;
}

char* Log_ReadLastN(uint32_t n, uint32_t *out_len)
{
    if (!g_sd_ready || !g_meta.initialized || g_meta.total_entries == 0) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t available = g_meta.total_entries;
    uint32_t to_read = (n < available) ? n : available;
    if (to_read > 200) to_read = 200;

    char* text_buf = (char*)malloc(to_read * 100 + 1);
    if (!text_buf) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t skip = available - to_read;
    uint32_t sec = g_meta.start_sector;
    uint16_t off = g_meta.start_offset;

    for (uint32_t i = 0; i < skip; i++) {
        off += sizeof(log_record_t);
        if (off >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            off = 0;
            sec++;
            if (sec > SD_LOG_DATA_END) sec = SD_LOG_DATA_START;
        }
    }

    uint32_t text_pos = 0;
    for (uint32_t i = 0; i < to_read; i++) {
        uint8_t sector_buf[SD_SECTOR_SIZE];
        if (sd_read_sectors(sec, 1, sector_buf) != 0) {
            free(text_buf);
            if (out_len) *out_len = 0;
            return NULL;
        }

        log_record_t rec;
        memcpy(&rec, sector_buf + off, sizeof(log_record_t));

        if (rec.magic == RECORD_MAGIC
            && rec.month >= 1 && rec.month <= 12
            && rec.day >= 1 && rec.day <= 31
            && rec.hour <= 23
            && rec.minute <= 59
            && rec.second <= 59) {
            int t_i = (int)rec.temp;
            int t_d = abs((int)(rec.temp * 10.0f) % 10);
            int z_i = (int)rec.zhuodu;
            int z_d = abs((int)(rec.zhuodu * 10.0f) % 10);
            int td_i = (int)rec.TDS;
            int td_d = abs((int)(rec.TDS * 10.0f) % 10);
            int ph_i = (int)rec.PH;
            int ph_d = abs((int)(rec.PH * 10.0f) % 10);
            int n = snprintf(text_buf + text_pos, 100,
                "%04d-%02d-%02d %02d:%02d:%02d  temp=%d.%d,zhuodu=%d.%d,TDS=%d.%d,PH=%d.%d,yewei=%d\n",
                2000 + rec.year, rec.month, rec.day,
                rec.hour, rec.minute, rec.second,
                t_i, t_d, z_i, z_d, td_i, td_d, ph_i, ph_d,
                (int)rec.yewei);
            if (n > 0 && n < 100) text_pos += n;
        }

        off += sizeof(log_record_t);
        if (off >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            off = 0;
            sec++;
            if (sec > SD_LOG_DATA_END) sec = SD_LOG_DATA_START;
        }
    }

    text_buf[text_pos] = '\0';
    if (out_len) *out_len = text_pos;
    return text_buf;
}

char* Log_ReadPage(uint32_t page, uint32_t page_size, uint32_t *out_len)
{
    if (!g_sd_ready || !g_meta.initialized || g_meta.total_entries == 0) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t total = g_meta.total_entries;

    int32_t end_pos = (int32_t)total - (int32_t)(page * page_size);
    if (end_pos <= 0) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    int32_t start_pos = (int32_t)total - (int32_t)((page + 1) * page_size);
    if (start_pos < 0) start_pos = 0;

    uint32_t to_read = (uint32_t)(end_pos - start_pos);
    if (to_read > page_size) to_read = page_size;
    if (to_read > 200) to_read = 200;

    char* text_buf = (char*)malloc(to_read * 100 + 1);
    if (!text_buf) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t sec = g_meta.start_sector;
    uint16_t off = g_meta.start_offset;

    for (uint32_t i = 0; i < (uint32_t)start_pos; i++) {
        off += sizeof(log_record_t);
        if (off >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            off = 0;
            sec++;
            if (sec > SD_LOG_DATA_END) sec = SD_LOG_DATA_START;
        }
    }

    uint32_t text_pos = 0;
    for (uint32_t i = 0; i < to_read; i++) {
        uint8_t sector_buf[SD_SECTOR_SIZE];
        if (sd_read_sectors(sec, 1, sector_buf) != 0) {
            free(text_buf);
            if (out_len) *out_len = 0;
            return NULL;
        }

        log_record_t rec;
        memcpy(&rec, sector_buf + off, sizeof(log_record_t));

        if (rec.magic == BOOT_MARKER_MAGIC) {
            int n = snprintf(text_buf + text_pos, 100, "=== BOOT #%d ===\n", (int)rec.temp);
            if (n > 0 && n < 100) text_pos += n;
        } else if (rec.magic == RECORD_MAGIC
            && rec.month >= 1 && rec.month <= 12
            && rec.day >= 1 && rec.day <= 31
            && rec.hour <= 23
            && rec.minute <= 59
            && rec.second <= 59) {
            int t_i = (int)rec.temp;
            int t_d = abs((int)(rec.temp * 10.0f) % 10);
            int z_i = (int)rec.zhuodu;
            int z_d = abs((int)(rec.zhuodu * 10.0f) % 10);
            int td_i = (int)rec.TDS;
            int td_d = abs((int)(rec.TDS * 10.0f) % 10);
            int ph_i = (int)rec.PH;
            int ph_d = abs((int)(rec.PH * 10.0f) % 10);
            int n = snprintf(text_buf + text_pos, 100,
                "%04d-%02d-%02d %02d:%02d:%02d  temp=%d.%d,zhuodu=%d.%d,TDS=%d.%d,PH=%d.%d,yewei=%d\n",
                2000 + rec.year, rec.month, rec.day,
                rec.hour, rec.minute, rec.second,
                t_i, t_d, z_i, z_d, td_i, td_d, ph_i, ph_d,
                (int)rec.yewei);
            if (n > 0 && n < 100) text_pos += n;
        }

        off += sizeof(log_record_t);
        if (off >= SD_SECTOR_SIZE - sizeof(log_record_t) + 1) {
            off = 0;
            sec++;
            if (sec > SD_LOG_DATA_END) sec = SD_LOG_DATA_START;
        }
    }

    text_buf[text_pos] = '\0';
    if (out_len) *out_len = text_pos;
    return text_buf;
}


char* Log_ReadCurrentBoot(uint32_t max_lines, uint32_t *out_len)
{
    if (!g_sd_ready || !g_meta.initialized || g_meta.total_entries == 0) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    if (!boot_marker_valid) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    enum { RS = sizeof(log_record_t), RPS = RECORDS_PER_SECTOR };
    enum { TOTAL_SEC = SD_LOG_DATA_END - SD_LOG_DATA_START + 1 };
    enum { TOTAL_REC = TOTAL_SEC * RPS };

    uint32_t start_idx = (boot_start_sector - SD_LOG_DATA_START) * RPS + boot_start_offset / RS;
    uint32_t curr_idx  = (g_meta.write_sector   - SD_LOG_DATA_START) * RPS + g_meta.write_offset   / RS;

    uint32_t total_recs;
    if (curr_idx >= start_idx)
        total_recs = curr_idx - start_idx;
    else
        total_recs = (TOTAL_REC - start_idx) + curr_idx;

    if (total_recs <= 1) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t data_records = total_recs - 1;
    uint32_t data_idx = start_idx + 1;
    if (data_idx >= TOTAL_REC) data_idx = 0;

    uint32_t to_read = data_records;
    if (to_read > max_lines) {
        uint32_t skip = to_read - max_lines;
        to_read = max_lines;
        data_idx += skip;
        if (data_idx >= TOTAL_REC) data_idx -= TOTAL_REC;
    }

    uint32_t data_sec = SD_LOG_DATA_START + data_idx / RPS;
    uint16_t data_off = (data_idx % RPS) * RS;

    char* text_buf = (char*)malloc(to_read * 100 + 1);
    if (!text_buf) {
        if (out_len) *out_len = 0;
        return NULL;
    }

    uint32_t text_pos = 0;
    for (uint32_t i = 0; i < to_read; i++) {
        uint8_t sbuf[SD_SECTOR_SIZE];
        if (sd_read_sectors(data_sec, 1, sbuf) != 0) {
            free(text_buf);
            if (out_len) *out_len = 0;
            return NULL;
        }

        log_record_t rec;
        memcpy(&rec, sbuf + data_off, sizeof(log_record_t));

        if (rec.magic == RECORD_MAGIC
            && rec.month >= 1 && rec.month <= 12
            && rec.day >= 1 && rec.day <= 31
            && rec.hour <= 23
            && rec.minute <= 59
            && rec.second <= 59) {
            int t_i = (int)rec.temp;
            int t_d = abs((int)(rec.temp * 10.0f) % 10);
            int z_i = (int)rec.zhuodu;
            int z_d = abs((int)(rec.zhuodu * 10.0f) % 10);
            int td_i = (int)rec.TDS;
            int td_d = abs((int)(rec.TDS * 10.0f) % 10);
            int ph_i = (int)rec.PH;
            int ph_d = abs((int)(rec.PH * 10.0f) % 10);
            int n = snprintf(text_buf + text_pos, 100,
                "%04d-%02d-%02d %02d:%02d:%02d  temp=%d.%d,zhuodu=%d.%d,TDS=%d.%d,PH=%d.%d,yewei=%d\n",
                2000 + rec.year, rec.month, rec.day,
                rec.hour, rec.minute, rec.second,
                t_i, t_d, z_i, z_d, td_i, td_d, ph_i, ph_d,
                (int)rec.yewei);
            if (n > 0 && n < 100) text_pos += n;
        }

        data_idx++;
        if (data_idx >= TOTAL_REC) data_idx = 0;
        data_sec = SD_LOG_DATA_START + data_idx / RPS;
        data_off = (data_idx % RPS) * RS;
    }

    text_buf[text_pos] = '\0';
    if (out_len) *out_len = text_pos;
    return text_buf;
}
