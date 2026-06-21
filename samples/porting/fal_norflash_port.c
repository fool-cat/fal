/*
 * Copyright (c) 2006-2024, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-06-21     fool-cat     standalone: use stdlib and standard C macros
 */

#include <fal.h>
#include <stdlib.h>
#include <string.h>
#include "fal_def.h"

#define FLASH_SECTOR_SIZE      ( 4 * 1024 )
#define FLASH_START_ADDR       0U
#define FLASH_END_ADDR         0x01000000U  // 16*1024*1024

#define FLASH_PROGRAM_MIN_SIZE 256  // 256 bytes
// Minimum program size for flash write
#define FLASH_PAGE_SIZE        FLASH_PROGRAM_MIN_SIZE  // 256 bytes

/**
 * @brief User must implement the following flash driver functions
 */
extern int norflash_init( void );
extern void norflash_read( uint8_t* pbuf, uint32_t addr, uint16_t datalen );
extern void norflash_write_page( uint8_t* pbuf, uint32_t addr, uint16_t datalen );
extern void norflash_erase_sector( uint32_t saddr );

static int init( void );
static int read( long offset, uint8_t* buf, size_t size );
static int write( long offset, const uint8_t* buf, size_t size );
static int erase( long offset, size_t size );

#define FAL_ALIGN_UP( size, align ) \
    ( ( ( size ) + ( align ) - 1 ) - ( ( ( size ) + ( align ) - 1 ) % ( align ) ) )
#define FAL_ALIGN_DOWN( size, align ) ( ( ( size ) / ( align ) ) * ( align ) )

static int32_t get_sector( uint32_t address )
{
    uint32_t sector = 0;
    if ( address < FLASH_END_ADDR && address >= FLASH_START_ADDR ) {
        address -= FLASH_START_ADDR;
        sector = address / FLASH_SECTOR_SIZE;
        return (int32_t)sector;
    }
    return -1;
}

static int init( void )
{
    norflash_init();
    return 0;
}


static int read( long offset, uint8_t* buf, size_t size )
{
    norflash_read( buf, (uint32_t)(offset + FLASH_START_ADDR), (uint16_t)size );
    return (int)size;
}

static uint32_t judge_whether_erase( uint8_t* sector_buf, uint16_t len )
{
    uint8_t* p = sector_buf;
    for ( size_t i = 0; i < len; i++ ) {
        if ( p[ i ] != 0xFF ) {
            return 1;
        }
    }
    return 0;
}
/**
 * @brief Write data within a sector boundary
 *
 * @param offset absolute address
 * @param buf data buffer
 * @param size write length from sector start, should be less than sector size
 * @return int
 */
static int write_sector( long offset, const uint8_t* buf, size_t size )
{
    uint32_t addr      = FLASH_START_ADDR + (uint32_t)offset;
    uint32_t addr_up   = FAL_ALIGN_UP( addr, FLASH_PAGE_SIZE );
    uint32_t addr_down = FAL_ALIGN_DOWN( addr, FLASH_PAGE_SIZE );

    uint32_t addr_end      = addr + (uint32_t)size;
    uint32_t addr_end_up   = FAL_ALIGN_UP( addr_end, FLASH_PAGE_SIZE );
    uint32_t addr_end_down = FAL_ALIGN_DOWN( addr_end, FLASH_PAGE_SIZE );

    uint32_t cur_addr      = addr_down;
    uint32_t max_write_len = 0;
    uint32_t write_len     = 0;
    while ( cur_addr < addr_end_up ) {
        if ( cur_addr < addr ) {
            max_write_len = ( addr_up - addr );
            write_len     = (uint32_t)size >= max_write_len ? max_write_len : (uint32_t)size;
            norflash_write_page( (uint8_t*)buf, addr, (uint16_t)write_len );
            buf += write_len;
        }
        else if ( cur_addr == addr_end_down ) {
            max_write_len = FLASH_PAGE_SIZE;
            write_len     = addr_end - cur_addr;
            write_len     = write_len >= max_write_len ? max_write_len : write_len;
            norflash_write_page( (uint8_t*)buf, cur_addr, (uint16_t)write_len );
        }
        else {
            norflash_write_page( (uint8_t*)buf, cur_addr, FLASH_PAGE_SIZE );
            buf += FLASH_PAGE_SIZE;
        }

        cur_addr += FLASH_PAGE_SIZE;
    }
    return (int)size;
}

static int write( long offset, const uint8_t* buf, size_t size )
{
    uint32_t addr      = FLASH_START_ADDR + (uint32_t)offset;
    uint32_t addr_up   = FAL_ALIGN_UP( addr, FLASH_SECTOR_SIZE );
    uint32_t addr_down = FAL_ALIGN_DOWN( addr, FLASH_SECTOR_SIZE );

    uint32_t addr_end      = addr + (uint32_t)size;
    uint32_t addr_end_up   = FAL_ALIGN_UP( addr_end, FLASH_SECTOR_SIZE );
    uint32_t addr_end_down = FAL_ALIGN_DOWN( addr_end, FLASH_SECTOR_SIZE );
    uint32_t cur_addr      = addr_down;

    uint32_t max_write_len = 0;
    uint32_t write_len     = 0;

    if ( addr_end_up > FLASH_END_ADDR || (int)addr_end_down < (int)FLASH_START_ADDR ) return -1;
    uint8_t* read_sector_buf = (uint8_t*)malloc( FLASH_SECTOR_SIZE );
    if ( read_sector_buf == NULL ) {
        return -2;
    }
    while ( cur_addr < addr_end_up ) {
        // First sector write
        if ( cur_addr < addr ) {
            read( (long)(cur_addr - FLASH_START_ADDR), read_sector_buf, FLASH_SECTOR_SIZE );
            max_write_len = ( addr_up - addr );
            write_len     = (uint32_t)size >= max_write_len ? max_write_len : (uint32_t)size;
            if ( judge_whether_erase( read_sector_buf + addr - cur_addr, (uint16_t)write_len ) ){
                norflash_erase_sector( (uint32_t)get_sector( cur_addr ) );
                memcpy( read_sector_buf + ( addr - cur_addr ), buf, write_len );
                write_sector( (long)cur_addr, read_sector_buf, FLASH_SECTOR_SIZE );
            }
            else {
                write_sector( (long)addr, buf, write_len );
            }
            buf += write_len;
        }
        // Last sector write
        else if ( cur_addr == addr_end_down ) {
            read( (long)(cur_addr - FLASH_START_ADDR), read_sector_buf, FLASH_SECTOR_SIZE );
            max_write_len = FLASH_SECTOR_SIZE;
            write_len     = addr_end - cur_addr;
            write_len     = write_len >= max_write_len ? max_write_len : write_len;
            if ( judge_whether_erase( read_sector_buf, (uint16_t)write_len ) ) {
                memcpy( read_sector_buf, buf, write_len );
                norflash_erase_sector( (uint32_t)get_sector( cur_addr ) );
                write_sector( (long)cur_addr, read_sector_buf, FLASH_SECTOR_SIZE );
            }
            else {
                write_sector( (long)cur_addr, buf, write_len );
            }
        }
        // Middle sector write - directly erase
        else {
            norflash_erase_sector( (uint32_t)get_sector( cur_addr ) );
            write_sector( (long)cur_addr, buf, FLASH_SECTOR_SIZE );
            buf += FLASH_SECTOR_SIZE;
        }
        cur_addr += FLASH_SECTOR_SIZE;
    }
    free( read_sector_buf );
    return (int)size;
}

static int erase( long offset, size_t size )
{
    int32_t  cur_erase_sector;
    uint32_t addr      = FLASH_START_ADDR + (uint32_t)offset;
    uint32_t addr_down = FAL_ALIGN_DOWN( addr, FLASH_SECTOR_SIZE );

    uint32_t addr_end    = addr + (uint32_t)size;
    uint32_t addr_end_up = FAL_ALIGN_UP( addr_end, FLASH_SECTOR_SIZE );
    uint32_t cur_addr    = addr_down;

    while ( cur_addr < addr_end_up ) {
        cur_erase_sector = get_sector( cur_addr );
        if ( cur_erase_sector == -1 ) {
            return (int)(cur_addr - addr);
        }
        norflash_erase_sector( (uint32_t)cur_erase_sector );
        cur_addr += FLASH_SECTOR_SIZE;
    }
    return (int)size;
}

const struct fal_flash_dev norflash0 = {
    .name       = "norflash0",
    .addr       = FLASH_START_ADDR,
    .len        = FLASH_END_ADDR - FLASH_START_ADDR,
    .blk_size   = FLASH_SECTOR_SIZE,
    .ops        = { init, read, write, erase },
    .write_gran = 1,
};
