#ifndef J2534_SKELETON_H
#define J2534_SKELETON_H

#ifdef _WIN32
#include <windows.h>
#define EXPORT_API extern "C" __declspec(dllexport) J2534_STATUS __stdcall
#else
#define EXPORT_API J2534_STATUS
#endif

#include <stdint.h>

// Standard J2534 Types
typedef int32_t J2534_STATUS;

#define STATUS_NOERROR 0x00
#define ERR_NOT_SUPPORTED 0x01
#define ERR_DEVICE_NOT_CONNECTED 0x07
#define ERR_TIMEOUT 0x08


struct PASSTHRU_MSG {
    uint32_t ProtocolID;
    uint32_t RxStatus;
    uint32_t TxFlags;
    uint32_t Timestamp;
    uint32_t DataSize;
    uint32_t ExtraDataIndex;
    uint8_t  Data[4128];
};

// Core API Functions that diagnostic software calls
EXPORT_API PassThruOpen(void* pName, uint32_t* pDeviceID);
EXPORT_API PassThruClose(uint32_t DeviceID);
EXPORT_API PassThruConnect(uint32_t DeviceID, uint32_t ProtocolID, uint32_t Flags, uint32_t BaudRate, uint32_t* pChannelID);
EXPORT_API PassThruDisconnect(uint32_t ChannelID);
EXPORT_API PassThruReadMsgs(uint32_t ChannelID, PASSTHRU_MSG* pMsg, uint32_t* pNumMsgs, uint32_t Timeout);
EXPORT_API PassThruWriteMsgs(uint32_t ChannelID, PASSTHRU_MSG* pMsg, uint32_t* pNumMsgs, uint32_t Timeout);
EXPORT_API PassThruStartMsgFilter(uint32_t ChannelID, uint32_t FilterType, PASSTHRU_MSG* pMaskMsg, PASSTHRU_MSG* pPatternMsg, PASSTHRU_MSG* pFlowControlMsg, uint32_t* pFilterID);
EXPORT_API PassThruStopMsgFilter(uint32_t ChannelID, uint32_t FilterID);

#endif // J2534_SKELETON_H
