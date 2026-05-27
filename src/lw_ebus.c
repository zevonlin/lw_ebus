/**
 * @file lw_ebus.c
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

#include "lw_ebus.h"

#if lw_ebus_rtos
void *ebus_lock = NULL;
#endif

static lw_ebus_t *sub_head = NULL;
uint8_t ebus_init = 0;

void lw_ebus_sync_init(void *lock)
{
    if(ebus_init != 0xA5){
        ebus_lock = lock;
        sub_head = NULL;
        ebus_init = 0xA5;
    }
}

void lw_ebus_sync_subscribe(lw_ebus_t *node, uint32_t src_mask, uint32_t evt_mask, ebus_event_cb cb)
{
#if lw_ebus_rtos
    if (ebus_lock == NULL) {
        return;
    }
#endif
    lw_ebus_lock(ebus_lock);
    lw_ebus_t *cur = sub_head;
    /* 检查节点是否存在，若存在则直接更新属性*/
    while (cur) {
        if (cur == node) {
            goto ex;
        }
        cur = cur->next;
    }
    /* 节点不存在 → 添加到链表头部并设置属性*/
    cur = node;
    node->next = sub_head;
    sub_head = node;
ex:
    cur->src_mask = src_mask;
    cur->evt_mask = evt_mask;
    cur->cb = cb;
    lw_ebus_unlock(ebus_lock);
}

void lw_ebus_sync_publish(uint32_t src_id, uint32_t evt_id, uint8_t direction, void *data)
{
#if lw_ebus_rtos
    if (ebus_lock == NULL) {
        return;
    }
#endif
    if (src_id >= 32 || evt_id >= 32) return; 
    lw_ebus_lock(ebus_lock);
    uint32_t src_bit = (1UL << src_id);
    uint32_t evt_bit = (1UL << evt_id);
    lw_ebus_t *node = sub_head;

    while (node != NULL) {
        if ((node->src_mask & src_bit) && (node->evt_mask & evt_bit)) {
            if(node->cb) {
                node->cb(src_id, evt_id, direction, data);
            }
        }
        /* 提前保存next，防止当前节点被删*/
        lw_ebus_t *next = node->next;
        node = next;
    }
    lw_ebus_unlock(ebus_lock);
}