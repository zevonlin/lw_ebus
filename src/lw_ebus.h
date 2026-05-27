/**
 * @file lw_ebus.h
 * @brief 轻量级事件总线
 *
 * @details 该事件总线适用于资源受限或需快速植入的嵌入式系统
 *          提供简单的发布-订阅机制，同步回调特性，直接响应事件并立刻执行回调，适合对时效性要求较高的场景
 *          事件拆分为来源与事件，以及事件发生条件，相当于最大可扩增32*32*4=4096个事件
 * @note Encoding for Chinese Comments :UTF8 (no BOM)
 * @warning 事件总线操作线程安全，但回调函数内应避免执行耗时操作或再次调用发布和订阅接口，以防止死锁和性能问题
 *
 * @author linzhiwei(zevonlin)
 * @email  zevonlin@gmail.com
 * @date 2026-05-07
 * @version 1.0.0
 *
 * @copyright Copyright (c) 2026 linzhiwei(zevonlin)
 * @license   SPDX-License-Identifier: Apache-2.0
 * 
 * @see https://github.com/zevonlin
 *
 * Change Logs:
 * Date           Author       Notes                                      version
 * 2026-05-07     linzhiwei    initial release                            v1.0.0
 */
#ifndef _LW_EBUS_H_
#define _LW_EBUS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>


#define lw_ebus_rtos          1

#if lw_ebus_rtos
#define lw_ebus_lock(lock)
#define lw_ebus_unlock(lock)
#else
#define lw_ebus_lock(lock)    ((void)0)
#define lw_ebus_unlock(lock)  ((void)0)
#endif

#define LW_EBUS_MARK(X) (1UL << (X))

typedef struct lw_ebus lw_ebus_t;
typedef void (*ebus_event_cb)(uint32_t src_id, uint32_t evt_id, uint8_t direction, void *data);

struct lw_ebus {
    uint32_t src_mask;
    uint32_t evt_mask;
    ebus_event_cb cb;
    struct lw_ebus *next;
} ;


/**
 * @brief 初始化事件总线
 * 
 * @param lock 
 */
void lw_ebus_sync_init(void *lock);

/**
 * @brief 订阅事件
 * @param node 订阅节点指针，需用户自行申请内存并维护生命周期
 * @param src_mask 来源掩码，32位，每位代表一个来源ID，1表示订阅该来源
 *                 ID号为0-31，使用LW_EBUS_MARK(X)宏定义可生成对应ID的掩码
 * @param evt_mask 事件掩码，32位，每位代表一个事件ID
 *                 ID号为0-31，使用LW_EBUS_MARK(X)宏定义可生成对应ID的掩码
 * @param cb 事件回调函数，当发布的事件与订阅条件匹配时被调用
 * @note 订阅节点需用户自行申请内存并维护生命周期，订阅关系由节点指针维护，重复订阅会覆盖之前的订阅关系
 */
void lw_ebus_sync_subscribe(lw_ebus_t *node, uint32_t src_mask, uint32_t evt_mask, ebus_event_cb cb);

/**
 * @brief 发布事件
 * @param src_id 来源ID
 * @param evt_id 事件ID
 * @param direction 事件方向 
 *        0 上报（主控发送至云端或外设，无需响应）
 *        1 下发（云端或外设发送至主控）
 *        2 请求 （主控发送至云端或外设，期望得到响应）
 *        3 内部事件（仅供事件总线内部使用，发布时会自动转换为上报事件）
 * @param data 数据指针
 * @note 发布事件时会遍历订阅链表，调用所有匹配的回调函数，回调函数参数为发布的事件信息
 * @warning 发布事件时会锁定事件总线，回调函数执行期间会阻塞其他发布和订阅操作，回调函数内应避免执行耗时操作或再次调用发布和订阅接口，以防止死锁和性能问题
 */
void lw_ebus_sync_publish(uint32_t src_id, uint32_t evt_id, uint8_t direction, void *data);

#ifdef __cplusplus
}
#endif

#endif

/* _LW_EBUS_H */
