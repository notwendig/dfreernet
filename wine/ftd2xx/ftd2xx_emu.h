/**
 * @file ftd2xx_emu.h
 * @brief Ftd2xx emu operations.
 */
#pragma once
struct _ft_device_list_info_node;
#include "_ft_device_list_info_node.h"
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Ft handle type used by this interface. */
typedef PVOID FT_HANDLE;
/** @brief Ft status type used by this interface. */
typedef ULONG FT_STATUS;
/** @brief Ft device type used by this interface. */
typedef ULONG FT_DEVICE;

/** @brief Supported states or choices for the operation. */
enum {
    /** @brief Ft ok state or value. */ FT_OK = 0,
    /** @brief Ft invalid handle state or value. */ FT_INVALID_HANDLE,
    /** @brief Ft device not found state or value. */ FT_DEVICE_NOT_FOUND,
    /** @brief Ft device not opened state or value. */ FT_DEVICE_NOT_OPENED,
    /** @brief Ft io error state or value. */ FT_IO_ERROR,
    /** @brief Ft insufficient resources state or value. */ FT_INSUFFICIENT_RESOURCES,
    /** @brief Ft invalid parameter state or value. */ FT_INVALID_PARAMETER,
    /** @brief Ft invalid baud rate state or value. */ FT_INVALID_BAUD_RATE,
    /** @brief Ft device not opened for erase state or value. */ FT_DEVICE_NOT_OPENED_FOR_ERASE,
    /** @brief Ft device not opened for write state or value. */ FT_DEVICE_NOT_OPENED_FOR_WRITE,
    /** @brief Ft failed to write device state or value. */ FT_FAILED_TO_WRITE_DEVICE,
    /** @brief Ft eeprom read failed state or value. */ FT_EEPROM_READ_FAILED,
    /** @brief Ft eeprom write failed state or value. */ FT_EEPROM_WRITE_FAILED,
    /** @brief Ft eeprom erase failed state or value. */ FT_EEPROM_ERASE_FAILED,
    /** @brief Ft eeprom not present state or value. */ FT_EEPROM_NOT_PRESENT,
    /** @brief Ft eeprom not programmed state or value. */ FT_EEPROM_NOT_PROGRAMMED,
    /** @brief Ft invalid args state or value. */ FT_INVALID_ARGS,
    /** @brief Ft not supported state or value. */ FT_NOT_SUPPORTED,
    /** @brief Ft other error state or value. */ FT_OTHER_ERROR,
    /** @brief Ft device list not ready state or value. */ FT_DEVICE_LIST_NOT_READY
};

/** @brief Ft open by serial number ABI flag or helper. */
#define FT_OPEN_BY_SERIAL_NUMBER 1
/** @brief Ft open by description ABI flag or helper. */
#define FT_OPEN_BY_DESCRIPTION 2
/** @brief Ft open by location ABI flag or helper. */
#define FT_OPEN_BY_LOCATION 4

/** @brief Ft event rxchar ABI flag or helper. */
#define FT_EVENT_RXCHAR 1
/** @brief Ft event modem status ABI flag or helper. */
#define FT_EVENT_MODEM_STATUS 2
/** @brief Ft event line status ABI flag or helper. */
#define FT_EVENT_LINE_STATUS 4

/** @brief Ft purge rx ABI flag or helper. */
#define FT_PURGE_RX 1
/** @brief Ft purge tx ABI flag or helper. */
#define FT_PURGE_TX 2

/** @brief Ft list number only ABI flag or helper. */
#define FT_LIST_NUMBER_ONLY 0x80000000u
/** @brief Ft list by index ABI flag or helper. */
#define FT_LIST_BY_INDEX 0x40000000u
/** @brief Ft list all ABI flag or helper. */
#define FT_LIST_ALL 0x20000000u

/** @brief Ft flags opened ABI flag or helper. */
#define FT_FLAGS_OPENED 1
/** @brief Ft flags hispeed ABI flag or helper. */
#define FT_FLAGS_HISPEED 2

/** @brief Supported states or choices for the operation. */
enum {
    /** @brief Ft device bm state or value. */ FT_DEVICE_BM,
    /** @brief Ft device am state or value. */ FT_DEVICE_AM,
    /** @brief Ft device 100 ax state or value. */ FT_DEVICE_100AX,
    /** @brief Ft device unknown state or value. */ FT_DEVICE_UNKNOWN,
    /** @brief Ft device 2232 c state or value. */ FT_DEVICE_2232C,
    /** @brief Ft device 232 r state or value. */ FT_DEVICE_232R,
    /** @brief Ft device 2232 h state or value. */ FT_DEVICE_2232H,
    /** @brief Ft device 4232 h state or value. */ FT_DEVICE_4232H,
    /** @brief Ft device 232 h state or value. */ FT_DEVICE_232H,
    /** @brief Ft device x series state or value. */ FT_DEVICE_X_SERIES
};

/** @brief Ft device list info node type used by this interface. */
typedef struct _ft_device_list_info_node FT_DEVICE_LIST_INFO_NODE;

/**
 * @brief Returns the ft open value.
 * @param deviceNumber Device number supplied by the caller.
 * @param pHandle P handle supplied by the caller.
 * @return The ft open result.
 */
FT_STATUS WINAPI FT_Open(int deviceNumber, FT_HANDLE *pHandle);
/**
 * @brief Returns the ft list devices value.
 * @param pArg1 P arg1 supplied by the caller.
 * @param pArg2 P arg2 supplied by the caller.
 * @param Flags Flags supplied by the caller.
 * @return The ft list devices result.
 */
FT_STATUS WINAPI FT_ListDevices(PVOID pArg1, PVOID pArg2, DWORD Flags);
/**
 * @brief Returns the ft close value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft close result.
 */
FT_STATUS WINAPI FT_Close(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft read value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param lpBuffer Lp buffer supplied by the caller.
 * @param dwBytesToRead Dw bytes to read supplied by the caller.
 * @param lpBytesReturned Lp bytes returned supplied by the caller.
 * @return The ft read result.
 */
FT_STATUS WINAPI FT_Read(FT_HANDLE ftHandle, LPVOID lpBuffer, DWORD dwBytesToRead,
                         LPDWORD lpBytesReturned);
/**
 * @brief Returns the ft write value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param lpBuffer Lp buffer supplied by the caller.
 * @param dwBytesToWrite Dw bytes to write supplied by the caller.
 * @param lpBytesWritten Lp bytes written supplied by the caller.
 * @return The ft write result.
 */
FT_STATUS WINAPI FT_Write(FT_HANDLE ftHandle, LPVOID lpBuffer, DWORD dwBytesToWrite,
                          LPDWORD lpBytesWritten);
/**
 * @brief Returns the ft io ctl value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param dwIoControlCode Dw io control code supplied by the caller.
 * @param lpInBuf Lp in buf supplied by the caller.
 * @param nInBufSize N in buf size supplied by the caller.
 * @param lpOutBuf Lp out buf supplied by the caller.
 * @param nOutBufSize N out buf size supplied by the caller.
 * @param lpBytesReturned Lp bytes returned supplied by the caller.
 * @param lpOverlapped Lp overlapped supplied by the caller.
 * @return The ft io ctl result.
 */
FT_STATUS WINAPI FT_IoCtl(FT_HANDLE ftHandle, DWORD dwIoControlCode, LPVOID lpInBuf,
                          DWORD nInBufSize, LPVOID lpOutBuf, DWORD nOutBufSize,
                          LPDWORD lpBytesReturned, LPOVERLAPPED lpOverlapped);
/**
 * @brief Returns the ft set baud rate value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param BaudRate Baud rate supplied by the caller.
 * @return The ft set baud rate result.
 */
FT_STATUS WINAPI FT_SetBaudRate(FT_HANDLE ftHandle, ULONG BaudRate);
/**
 * @brief Returns the ft set data characteristics value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param WordLength Word length supplied by the caller.
 * @param StopBits Stop bits supplied by the caller.
 * @param Parity Parity supplied by the caller.
 * @return The ft set data characteristics result.
 */
FT_STATUS WINAPI FT_SetDataCharacteristics(FT_HANDLE ftHandle, UCHAR WordLength, UCHAR StopBits,
                                           UCHAR Parity);
/**
 * @brief Returns the ft set flow control value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param FlowControl Flow control supplied by the caller.
 * @param XonChar Xon char supplied by the caller.
 * @param XoffChar Xoff char supplied by the caller.
 * @return The ft set flow control result.
 */
FT_STATUS WINAPI FT_SetFlowControl(FT_HANDLE ftHandle, USHORT FlowControl, UCHAR XonChar,
                                   UCHAR XoffChar);
/**
 * @brief Returns the ft reset device value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft reset device result.
 */
FT_STATUS WINAPI FT_ResetDevice(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft set dtr value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft set dtr result.
 */
FT_STATUS WINAPI FT_SetDtr(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft clr dtr value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft clr dtr result.
 */
FT_STATUS WINAPI FT_ClrDtr(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft set rts value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft set rts result.
 */
FT_STATUS WINAPI FT_SetRts(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft clr rts value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft clr rts result.
 */
FT_STATUS WINAPI FT_ClrRts(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft get modem status value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param pModemStatus P modem status supplied by the caller.
 * @return The ft get modem status result.
 */
FT_STATUS WINAPI FT_GetModemStatus(FT_HANDLE ftHandle, ULONG *pModemStatus);
/**
 * @brief Returns the ft set chars value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param EventChar Event char supplied by the caller.
 * @param EventCharEnabled Event char enabled supplied by the caller.
 * @param ErrorChar Error char supplied by the caller.
 * @param ErrorCharEnabled Error char enabled supplied by the caller.
 * @return The ft set chars result.
 */
FT_STATUS WINAPI FT_SetChars(FT_HANDLE ftHandle, UCHAR EventChar, UCHAR EventCharEnabled,
                             UCHAR ErrorChar, UCHAR ErrorCharEnabled);
/**
 * @brief Returns the ft purge value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param Mask Mask supplied by the caller.
 * @return The ft purge result.
 */
FT_STATUS WINAPI FT_Purge(FT_HANDLE ftHandle, ULONG Mask);
/**
 * @brief Returns the ft set timeouts value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param ReadTimeout Read timeout supplied by the caller.
 * @param WriteTimeout Write timeout supplied by the caller.
 * @return The ft set timeouts result.
 */
FT_STATUS WINAPI FT_SetTimeouts(FT_HANDLE ftHandle, ULONG ReadTimeout, ULONG WriteTimeout);
/**
 * @brief Returns the ft get queue status value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param dwRxBytes Dw rx bytes supplied by the caller.
 * @return The ft get queue status result.
 */
FT_STATUS WINAPI FT_GetQueueStatus(FT_HANDLE ftHandle, DWORD *dwRxBytes);
/**
 * @brief Returns the ft set event notification value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param Mask Mask supplied by the caller.
 * @param Param Param supplied by the caller.
 * @return The ft set event notification result.
 */
FT_STATUS WINAPI FT_SetEventNotification(FT_HANDLE ftHandle, DWORD Mask, PVOID Param);
/**
 * @brief Returns the ft get status value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param dwRxBytes Dw rx bytes supplied by the caller.
 * @param dwTxBytes Dw tx bytes supplied by the caller.
 * @param dwEventDWord Dw event dword supplied by the caller.
 * @return The ft get status result.
 */
FT_STATUS WINAPI FT_GetStatus(FT_HANDLE ftHandle, DWORD *dwRxBytes, DWORD *dwTxBytes,
                              DWORD *dwEventDWord);
/**
 * @brief Returns the ft get event status value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param dwEventDWord Dw event dword supplied by the caller.
 * @return The ft get event status result.
 */
FT_STATUS WINAPI FT_GetEventStatus(FT_HANDLE ftHandle, DWORD *dwEventDWord);
/**
 * @brief Returns the ft set break on value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft set break on result.
 */
FT_STATUS WINAPI FT_SetBreakOn(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft set break off value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft set break off result.
 */
FT_STATUS WINAPI FT_SetBreakOff(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft set wait mask value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param Mask Mask supplied by the caller.
 * @return The ft set wait mask result.
 */
FT_STATUS WINAPI FT_SetWaitMask(FT_HANDLE ftHandle, DWORD Mask);
/**
 * @brief Returns the ft wait on mask value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param Mask Mask supplied by the caller.
 * @return The ft wait on mask result.
 */
FT_STATUS WINAPI FT_WaitOnMask(FT_HANDLE ftHandle, DWORD *Mask);
/**
 * @brief Returns the ft set divisor value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param Divisor Divisor supplied by the caller.
 * @return The ft set divisor result.
 */
FT_STATUS WINAPI FT_SetDivisor(FT_HANDLE ftHandle, USHORT Divisor);
/**
 * @brief Returns the ft open ex value.
 * @param pArg1 P arg1 supplied by the caller.
 * @param Flags Flags supplied by the caller.
 * @param pHandle P handle supplied by the caller.
 * @return The ft open ex result.
 */
FT_STATUS WINAPI FT_OpenEx(PVOID pArg1, DWORD Flags, FT_HANDLE *pHandle);
/**
 * @brief Returns the ft set latency timer value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param ucLatency Uc latency supplied by the caller.
 * @return The ft set latency timer result.
 */
FT_STATUS WINAPI FT_SetLatencyTimer(FT_HANDLE ftHandle, UCHAR ucLatency);
/**
 * @brief Returns the ft get latency timer value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param pucLatency Puc latency supplied by the caller.
 * @return The ft get latency timer result.
 */
FT_STATUS WINAPI FT_GetLatencyTimer(FT_HANDLE ftHandle, PUCHAR pucLatency);
/**
 * @brief Returns the ft set bit mode value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param ucMask Uc mask supplied by the caller.
 * @param ucEnable Uc enable supplied by the caller.
 * @return The ft set bit mode result.
 */
FT_STATUS WINAPI FT_SetBitMode(FT_HANDLE ftHandle, UCHAR ucMask, UCHAR ucEnable);
/**
 * @brief Returns the ft get bit mode value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param pucMode Puc mode supplied by the caller.
 * @return The ft get bit mode result.
 */
FT_STATUS WINAPI FT_GetBitMode(FT_HANDLE ftHandle, PUCHAR pucMode);
/**
 * @brief Returns the ft set usbparameters value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param ulInTransferSize Ul in transfer size supplied by the caller.
 * @param ulOutTransferSize Ul out transfer size supplied by the caller.
 * @return The ft set usbparameters result.
 */
FT_STATUS WINAPI FT_SetUSBParameters(FT_HANDLE ftHandle, ULONG ulInTransferSize,
                                     ULONG ulOutTransferSize);
/**
 * @brief Returns the ft ee uaread value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param pucData Puc data supplied by the caller.
 * @param dwDataLen Dw data len supplied by the caller.
 * @param lpdwBytesRead Lpdw bytes read supplied by the caller.
 * @return The ft ee uaread result.
 */
FT_STATUS WINAPI FT_EE_UARead(FT_HANDLE ftHandle, PUCHAR pucData, DWORD dwDataLen,
                              LPDWORD lpdwBytesRead);
/**
 * @brief Returns the ft ee uasize value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param lpdwSize Lpdw size supplied by the caller.
 * @return The ft ee uasize result.
 */
FT_STATUS WINAPI FT_EE_UASize(FT_HANDLE ftHandle, LPDWORD lpdwSize);
/**
 * @brief Returns the ft ee uawrite value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param pucData Puc data supplied by the caller.
 * @param dwDataLen Dw data len supplied by the caller.
 * @return The ft ee uawrite result.
 */
FT_STATUS WINAPI FT_EE_UAWrite(FT_HANDLE ftHandle, PUCHAR pucData, DWORD dwDataLen);
/**
 * @brief Returns the ft stop in task value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft stop in task result.
 */
FT_STATUS WINAPI FT_StopInTask(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft restart in task value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft restart in task result.
 */
FT_STATUS WINAPI FT_RestartInTask(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft reset port value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft reset port result.
 */
FT_STATUS WINAPI FT_ResetPort(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft cycle port value.
 * @param ftHandle Ft handle supplied by the caller.
 * @return The ft cycle port result.
 */
FT_STATUS WINAPI FT_CyclePort(FT_HANDLE ftHandle);
/**
 * @brief Returns the ft create device info list value.
 * @param lpdwNumDevs Lpdw num devs supplied by the caller.
 * @return The ft create device info list result.
 */
FT_STATUS WINAPI FT_CreateDeviceInfoList(LPDWORD lpdwNumDevs);
/**
 * @brief Returns the ft get device info list value.
 * @param pDest P dest supplied by the caller.
 * @param lpdwNumDevs Lpdw num devs supplied by the caller.
 * @return The ft get device info list result.
 */
FT_STATUS WINAPI FT_GetDeviceInfoList(FT_DEVICE_LIST_INFO_NODE *pDest, LPDWORD lpdwNumDevs);
/**
 * @brief Returns the ft get driver version value.
 * @param ftHandle Ft handle supplied by the caller.
 * @param lpdwVersion Lpdw version supplied by the caller.
 * @return The ft get driver version result.
 */
FT_STATUS WINAPI FT_GetDriverVersion(FT_HANDLE ftHandle, LPDWORD lpdwVersion);
/**
 * @brief Returns the ft get library version value.
 * @param lpdwVersion Lpdw version supplied by the caller.
 * @return The ft get library version result.
 */
FT_STATUS WINAPI FT_GetLibraryVersion(LPDWORD lpdwVersion);

#ifdef __cplusplus
}
#endif
