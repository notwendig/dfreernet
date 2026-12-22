/**
 * @file WinSockApi.h
 * @brief Resolved winsock function pointers used by the pe32 can proxy client.
 */
#pragma once
#include "types.h"

namespace detail_ftd2xx {
/**
 * @brief Resolved WinSock function pointers used by the PE32 CAN proxy client.
 */
struct WinSockApi {
    /**
     * @brief Module handle retained by this instance.
     */
    HMODULE moduleHandle = nullptr;
    /** @brief Resolved callback used by the platform adapter.  * @return The value or result
     * described by this operation.
     */
    int(WSAAPI *startup)(WORD argument1, LPWSADATA argument2) = nullptr;
    /**
     * @brief Performs socket for win sock api.
     * @param argument1 Argument1 supplied by the caller.
     * @param argument2 Argument2 supplied by the caller.
     * @param argument3 Argument3 supplied by the caller.
     */
    SOCKET(WSAAPI *socket_fn)(int argument1, int argument2, int argument3) = nullptr;
    /** @brief Resolved callback used by the platform adapter.  * @return The value or result
     * described by this operation.
     */
    int(WSAAPI *close_fn)(SOCKET argument1) = nullptr;
    /** @brief Resolved callback used by the platform adapter.  * @return The value or result
     * described by this operation.
     */
    int(WSAAPI *sendto_fn)(SOCKET argument1, const char *argument2, int argument3, int argument4,
                           const sockaddr *argument5, int argument6) = nullptr;
    /** @brief Resolved callback used by the platform adapter.  * @return The value or result
     * described by this operation.
     */
    int(WSAAPI *recvfrom_fn)(SOCKET argument1, char *argument2, int argument3, int argument4,
                             sockaddr *argument5, int *argument6) = nullptr;
    /** @brief Resolved callback used by the platform adapter.  * @return The value or result
     * described by this operation.
     */
    int(WSAAPI *ioctl_fn)(SOCKET argument1, long argument2, u_long *argument3) = nullptr;
    /** @brief Resolved callback used by the platform adapter.  * @return The value or result
     * described by this operation.
     */
    int(WSAAPI *last_error)() = nullptr;
};
} // namespace detail_ftd2xx
