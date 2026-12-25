#ifndef PORTMACRO_H
#define PORTMACRO_H

#include <stdint.h>
#include <stddef.h>

typedef long          BaseType_t;
typedef unsigned long UBaseType_t;
typedef uint32_t      TickType_t;
typedef uintptr_t     StackType_t;

#define portCHAR                    char
#define portFLOAT                   float
#define portDOUBLE                  double
#define portLONG                    long
#define portSHORT                   short
#define portSTACK_TYPE              StackType_t
#define portBASE_TYPE               BaseType_t
#define portPOINTER_SIZE_TYPE       uintptr_t

#define portMAX_DELAY               ( ( TickType_t ) 0xffffffffUL )
#define portTICK_PERIOD_MS          ( ( TickType_t ) 1000 / configTICK_RATE_HZ )
#define portBYTE_ALIGNMENT          8
#define portSTACK_GROWTH            ( -1 )
#define portNUM_CONFIGURABLE_REGIONS 1
#define portHAS_STACK_OVERFLOW_CHECKING 0
#define portUSING_MPU_WRAPPERS      0

void vPortEnterCritical( void );
void vPortExitCritical( void );

#define portENTER_CRITICAL()                    vPortEnterCritical()
#define portEXIT_CRITICAL()                     vPortExitCritical()
#define portSET_INTERRUPT_MASK_FROM_ISR()       ( ( UBaseType_t ) 0 )
#define portCLEAR_INTERRUPT_MASK_FROM_ISR( x )  ( ( void ) ( x ) )
#define portDISABLE_INTERRUPTS()                ( ( void ) 0 )
#define portENABLE_INTERRUPTS()                 ( ( void ) 0 )
#define portYIELD_FROM_ISR( x )                 ( ( void ) ( x ) )
#define portNOP()                               ( ( void ) 0 )
#define portMEMORY_BARRIER()                    ( ( void ) 0 )

#endif
