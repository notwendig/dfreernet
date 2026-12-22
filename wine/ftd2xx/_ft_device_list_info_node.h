/**
 * @file _ft_device_list_info_node.h
 * @brief Abi-compatible ftd2xx device enumeration record.
 */
#pragma once
#include <windows.h>

/**
 * @brief ABI-compatible FTD2XX device enumeration record.
 */
struct _ft_device_list_info_node {
    /**
     * @brief Flags retained by this instance.
     */
    ULONG Flags;
    /**
     * @brief Type retained by this instance.
     */
    ULONG Type;
    /**
     * @brief Id retained by this instance.
     */
    ULONG ID;
    /**
     * @brief Loc id retained by this instance.
     */
    DWORD LocId;
    /**
     * @brief Serial number retained by this instance.
     */
    char SerialNumber[16];
    /**
     * @brief Description retained by this instance.
     */
    char Description[64];
    /**
     * @brief Ft handle retained by this instance.
     */
    PVOID ftHandle;
};
