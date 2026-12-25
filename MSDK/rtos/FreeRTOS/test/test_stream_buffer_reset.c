#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "stream_buffer.h"

static int xFailures = 0;

#define CHECK( x )                                                       \
    do                                                                   \
    {                                                                    \
        if( ( x ) == 0 )                                                 \
        {                                                                \
            fprintf( stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x ); \
            xFailures++;                                                 \
        }                                                                \
    } while( 0 )

static int xDummyTask;

void vPortEnterCritical( void )
{
}

void vPortExitCritical( void )
{
}

void portYIELD( void )
{
}

void * pvPortMalloc( size_t xSize )
{
    return malloc( xSize );
}

void vPortFree( void * pv )
{
    free( pv );
}

void vTaskSuspendAll( void )
{
}

BaseType_t xTaskResumeAll( void )
{
    return pdTRUE;
}

void vTaskSetTimeOutState( TimeOut_t * const pxTimeOut )
{
    memset( pxTimeOut, 0, sizeof( *pxTimeOut ) );
}

BaseType_t xTaskCheckForTimeOut( TimeOut_t * const pxTimeOut,
                                 TickType_t * const pxTicksToWait )
{
    ( void ) pxTimeOut;
    ( void ) pxTicksToWait;
    return pdTRUE;
}

TaskHandle_t xTaskGetCurrentTaskHandle( void )
{
    return ( TaskHandle_t ) &xDummyTask;
}

BaseType_t xTaskGenericNotify( TaskHandle_t xTaskToNotify,
                               UBaseType_t uxIndexToNotify,
                               uint32_t ulValue,
                               eNotifyAction eAction,
                               uint32_t * pulPreviousNotificationValue )
{
    ( void ) xTaskToNotify;
    ( void ) uxIndexToNotify;
    ( void ) ulValue;
    ( void ) eAction;
    ( void ) pulPreviousNotificationValue;
    return pdPASS;
}

BaseType_t xTaskGenericNotifyFromISR( TaskHandle_t xTaskToNotify,
                                      UBaseType_t uxIndexToNotify,
                                      uint32_t ulValue,
                                      eNotifyAction eAction,
                                      uint32_t * pulPreviousNotificationValue,
                                      BaseType_t * pxHigherPriorityTaskWoken )
{
    ( void ) xTaskToNotify;
    ( void ) uxIndexToNotify;
    ( void ) ulValue;
    ( void ) eAction;
    ( void ) pulPreviousNotificationValue;
    ( void ) pxHigherPriorityTaskWoken;
    return pdPASS;
}

BaseType_t xTaskGenericNotifyWait( UBaseType_t uxIndexToWaitOn,
                                   uint32_t ulBitsToClearOnEntry,
                                   uint32_t ulBitsToClearOnExit,
                                   uint32_t * pulNotificationValue,
                                   TickType_t xTicksToWait )
{
    ( void ) uxIndexToWaitOn;
    ( void ) ulBitsToClearOnEntry;
    ( void ) ulBitsToClearOnExit;
    ( void ) pulNotificationValue;
    ( void ) xTicksToWait;
    return pdFALSE;
}

BaseType_t xTaskGenericNotifyStateClear( TaskHandle_t xTask,
                                         UBaseType_t uxIndexToClear )
{
    ( void ) xTask;
    ( void ) uxIndexToClear;
    return pdPASS;
}

static void prvTestReset( void )
{
    StreamBufferHandle_t xStreamBuffer;
    const size_t xBufferSize = 32;
    uint8_t ucData[ 4 ] = { 1, 2, 3, 4 };
    const UBaseType_t uxIndex = 3;

    xStreamBuffer = xStreamBufferCreate( xBufferSize, 1 );
    CHECK( xStreamBuffer != NULL );

    CHECK( uxStreamBufferGetStreamBufferNotificationIndex( xStreamBuffer ) == tskDEFAULT_INDEX_TO_NOTIFY );

    vStreamBufferSetStreamBufferNotificationIndex( xStreamBuffer, uxIndex );
    CHECK( uxStreamBufferGetStreamBufferNotificationIndex( xStreamBuffer ) == uxIndex );

    CHECK( xStreamBufferSend( xStreamBuffer, ucData, sizeof( ucData ), 0 ) == sizeof( ucData ) );

    CHECK( xStreamBufferReset( xStreamBuffer ) == pdPASS );
    CHECK( uxStreamBufferGetStreamBufferNotificationIndex( xStreamBuffer ) == uxIndex );
    CHECK( xStreamBufferBytesAvailable( xStreamBuffer ) == 0 );

    CHECK( xStreamBufferSend( xStreamBuffer, ucData, sizeof( ucData ), 0 ) == sizeof( ucData ) );
    CHECK( xStreamBufferResetFromISR( xStreamBuffer ) == pdPASS );
    CHECK( uxStreamBufferGetStreamBufferNotificationIndex( xStreamBuffer ) == uxIndex );
    CHECK( xStreamBufferBytesAvailable( xStreamBuffer ) == 0 );

    vStreamBufferDelete( xStreamBuffer );
}

static void prvTestStaticReset( void )
{
    uint8_t ucStorage[ 32 ];
    StaticStreamBuffer_t xStaticStreamBuffer;
    StreamBufferHandle_t xStreamBuffer;
    uint8_t ucData[ 4 ] = { 1, 2, 3, 4 };
    const UBaseType_t uxIndex = 5;

    xStreamBuffer = xStreamBufferCreateStatic( sizeof( ucStorage ), 1, ucStorage, &xStaticStreamBuffer );
    CHECK( xStreamBuffer != NULL );

    vStreamBufferSetStreamBufferNotificationIndex( xStreamBuffer, uxIndex );
    CHECK( xStreamBufferSend( xStreamBuffer, ucData, sizeof( ucData ), 0 ) == sizeof( ucData ) );

    CHECK( xStreamBufferReset( xStreamBuffer ) == pdPASS );
    CHECK( uxStreamBufferGetStreamBufferNotificationIndex( xStreamBuffer ) == uxIndex );
    CHECK( xStreamBufferBytesAvailable( xStreamBuffer ) == 0 );

    CHECK( xStreamBufferSend( xStreamBuffer, ucData, sizeof( ucData ), 0 ) == sizeof( ucData ) );
    CHECK( xStreamBufferResetFromISR( xStreamBuffer ) == pdPASS );
    CHECK( uxStreamBufferGetStreamBufferNotificationIndex( xStreamBuffer ) == uxIndex );
    CHECK( xStreamBufferBytesAvailable( xStreamBuffer ) == 0 );
}

int main( void )
{
    prvTestReset();
    prvTestStaticReset();

    if( xFailures == 0 )
    {
        printf( "stream_buffer reset notification index tests passed\n" );
    }
    else
    {
        printf( "%d test(s) failed\n", xFailures );
    }

    return xFailures == 0 ? 0 : 1;
}
