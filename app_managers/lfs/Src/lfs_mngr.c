#include "lfs_mngr.h"
#include "flash_common.h"
#include "n25q512a.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "logs.h"

#define LFS_MODULE     "LFS"

static lfs_t * pxLfsCtx = NULL;
lfs_file_t file;
xSemaphoreHandle lfs_mtx;

lfs_t * pxGetDefaultFsCtx( void )
{
    while( pxLfsCtx == NULL )
    {
        LogDebug( "Waiting for FS Initialization." );
        /* Wait for FS to be initialized */
        vTaskDelay( 1000 );
        /*TODO block on an event group bit instead */
    }

    return pxLfsCtx;
}

static int lfs_rp2040_lock(const struct lfs_config *c)
{
  int status = LFS_ERR_IO;
  if (pdTRUE == xSemaphoreTake(lfs_mtx, pdMS_TO_TICKS(100)))
  {
    status = LFS_ERR_OK;
  }
  return status;
}

static int lfs_rp2040_unlock(const struct lfs_config *c)
{
  int status = LFS_ERR_IO;
  if (pdTRUE == xSemaphoreGive(lfs_mtx))
  {
    status = LFS_ERR_OK;
  }
  return status;
}

struct LfsPortCtx
{
    SemaphoreHandle_t xMutex;
    TickType_t xBlockTime;
};

static void vPopulateConfig( struct lfs_config * pxCfg,
                             struct LfsPortCtx * pxCtx )
{
    /* Read size is one word */
    pxCfg->read_size = N25Q512A_PAGE_SIZE;
    pxCfg->prog_size = N25Q512A_PAGE_SIZE;

    /* Number of erasable blocks */
    pxCfg->block_count = (N25Q512A_SECTOR_COUNT - FLASH_RESERVED_SUBSECTOR_CNT);
    pxCfg->block_size = N25Q512A_SUBSECTOR_SIZE;

    pxCfg->context = pxCtx;

    pxCfg->read = lfs_port_read;
    pxCfg->prog = lfs_port_prog;
    pxCfg->erase = lfs_port_erase;
    pxCfg->sync = lfs_port_sync;

    /* controls wear leveling */
    pxCfg->block_cycles = 500;
    pxCfg->cache_size = N25Q512A_SUBSECTOR_SIZE;
    pxCfg->lookahead_size = 256;
    pxCfg->lock  = lfs_rp2040_lock,
    pxCfg->unlock = lfs_rp2040_unlock,
    pxCfg->read_buffer = NULL;
    pxCfg->prog_buffer = NULL;
    pxCfg->lookahead_buffer = NULL;

    /* Accept default maximums for now */
    pxCfg->name_max = 0;
    pxCfg->file_max = 0;
    pxCfg->attr_max = 0;
    pxCfg->metadata_max = 0;
}

const struct lfs_config * pxInitializeQSPIFlashFs( TickType_t xBlockTime )
{
    /* Allocate space for lfs_config struct */
    struct lfs_config * pxCfg = ( struct lfs_config * ) pvPortMalloc( sizeof( struct lfs_config ) );

    configASSERT( pxCfg != NULL );

    struct LfsPortCtx * pxCtx = ( struct LfsPortCtx * ) ( pvPortMalloc( sizeof( struct LfsPortCtx ) ) );
    configASSERT( pxCtx != NULL );

    pxCtx->xBlockTime = xBlockTime;
    pxCtx->xMutex = xSemaphoreCreateMutex();

    configASSERT( pxCtx->xMutex != NULL );

    vPopulateConfig( pxCfg, pxCtx );

    ( void ) xSemaphoreGive( pxCtx->xMutex );

    return pxCfg;
}

int lfs_init( void )
{
    lfs_mtx = xSemaphoreCreateMutex();

    static lfs_t xLfsCtx = { 0 };

    struct lfs_info xDirInfo = { 0 };

    /* Block time of up to 1 s for filesystem to initialize */
    const struct lfs_config * pxCfg = pxInitializeQSPIFlashFs( pdMS_TO_TICKS( 10 * 1000 ) );

    /* mount the filesystem */
    int err = lfs_mount( &xLfsCtx, pxCfg);

    /* format if we can't mount the filesystem
     * this should only happen on the first boot
     */
    if( err != LFS_ERR_OK )
    {
        DBG_LOG(LFS_MODULE,  "Failed to mount partition. Formatting..." );
        err = lfs_format( &xLfsCtx, pxCfg );

        if( err == 0 )
        {
            err = lfs_mount( &xLfsCtx, pxCfg);
        }

        if( err != LFS_ERR_OK )
        {
            DBG_LOG(LFS_MODULE,  "Failed to format littlefs device." );
        }
    }

    if( lfs_stat( &xLfsCtx, "/cfg", &xDirInfo ) == LFS_ERR_NOENT )
    {
        err = lfs_mkdir( &xLfsCtx, "/cfg" );

        if( err != LFS_ERR_OK )
        {
            DBG_LOG(LFS_MODULE,  "Failed to create /cfg directory." );
        }
    }

    if( lfs_stat( &xLfsCtx, "/ota", &xDirInfo ) == LFS_ERR_NOENT )
    {
        err = lfs_mkdir( &xLfsCtx, "/ota" );

        if( err != LFS_ERR_OK )
        {
            DBG_LOG(LFS_MODULE,  "Failed to create /ota directory." );
        }
    }

    if( err == 0 )
    {
        /* Export the FS context */
        pxLfsCtx = &xLfsCtx;
    }

    return err;
}
