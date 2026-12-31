/* SCSIPORT imports with the names SCSIPORT.LIB exports.
 *
 * The DDK headers declare them with no calling convention because Microsoft
 * built miniports with stdcall as the default (/Gz). gcc's -mrtd does the same
 * but does not add the @bytes decoration the import library carries, so each
 * import is declared here with its exported name, and the DDK's own prototype
 * is renamed out of the way before srb.h is read. */
#ifndef T130X_PORT_H
#define T130X_PORT_H

#define ScsiPortInitialize          ddk_ScsiPortInitialize
#define ScsiPortReadPortUchar       ddk_ScsiPortReadPortUchar
#define ScsiPortWritePortUchar      ddk_ScsiPortWritePortUchar
#define ScsiPortReadPortBufferUshort  ddk_ScsiPortReadPortBufferUshort
#define ScsiPortWritePortBufferUshort ddk_ScsiPortWritePortBufferUshort
#define ScsiPortReadRegisterBufferUchar  ddk_ScsiPortReadRegisterBufferUchar
#define ScsiPortWriteRegisterBufferUchar ddk_ScsiPortWriteRegisterBufferUchar
#define ScsiPortGetDeviceBase ddk_ScsiPortGetDeviceBase
#define ScsiPortStallExecution      ddk_ScsiPortStallExecution
#define ScsiPortNotification        ddk_ScsiPortNotification
#define ScsiPortCompleteRequest     ddk_ScsiPortCompleteRequest

#include <miniport.h>
#include <srb.h>

#undef ScsiPortInitialize
#undef ScsiPortReadPortUchar
#undef ScsiPortWritePortUchar
#undef ScsiPortReadPortBufferUshort
#undef ScsiPortWritePortBufferUshort
#undef ScsiPortReadPortBufferUlong
#undef ScsiPortWritePortBufferUlong
#undef ScsiPortReadRegisterBufferUchar
#undef ScsiPortWriteRegisterBufferUchar
#undef ScsiPortGetDeviceBase
#undef ScsiPortStallExecution
#undef ScsiPortNotification
#undef ScsiPortCompleteRequest

ULONG ScsiPortInitialize( PVOID, PVOID, struct _HW_INITIALIZATION_DATA *, PVOID )
    __asm__( "_ScsiPortInitialize@16" );
UCHAR ScsiPortReadPortUchar( PUCHAR ) __asm__( "_ScsiPortReadPortUchar@4" );
VOID  ScsiPortWritePortUchar( PUCHAR, UCHAR ) __asm__( "_ScsiPortWritePortUchar@8" );
VOID  ScsiPortReadPortBufferUshort( PUSHORT, PUSHORT, ULONG )
    __asm__( "_ScsiPortReadPortBufferUshort@12" );
VOID  ScsiPortWritePortBufferUshort( PUSHORT, PUSHORT, ULONG )
    __asm__( "_ScsiPortWritePortBufferUshort@12" );
VOID  ScsiPortReadPortBufferUlong( PULONG, PULONG, ULONG )
    __asm__( "_ScsiPortReadPortBufferUlong@12" );
VOID  ScsiPortWritePortBufferUlong( PULONG, PULONG, ULONG )
    __asm__( "_ScsiPortWritePortBufferUlong@12" );
VOID  ScsiPortReadRegisterBufferUchar( PUCHAR, PUCHAR, ULONG )
    __asm__( "_ScsiPortReadRegisterBufferUchar@12" );
VOID  ScsiPortWriteRegisterBufferUchar( PUCHAR, PUCHAR, ULONG )
    __asm__( "_ScsiPortWriteRegisterBufferUchar@12" );
PVOID ScsiPortGetDeviceBase( PVOID, INTERFACE_TYPE, ULONG, SCSI_PHYSICAL_ADDRESS, ULONG, BOOLEAN )
    __asm__( "_ScsiPortGetDeviceBase@28" );
VOID  ScsiPortStallExecution( ULONG ) __asm__( "_ScsiPortStallExecution@4" );
VOID  ScsiPortCompleteRequest( PVOID, UCHAR, UCHAR, UCHAR, UCHAR )
    __asm__( "_ScsiPortCompleteRequest@20" );
/* Variadic, so the caller pops: cdecl, undecorated. */
VOID  __attribute__(( cdecl )) ScsiPortNotification( ULONG, PVOID, ... )
    __asm__( "_ScsiPortNotification" );

#endif
