/**
 * @file ecat_app.c
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-17
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "ecat_slv.h"
#include "utypes.h"
_Objects Obj;


/**
 * @brief RXPDO_update(),即从站接受到数据之后会调用下面这个回调函数
 * 
 */
void cb_set_outputs(void){

}


/**
 * @brief TXPDO_update()调用前会调用下面这个回调函数,可以在这个函数
    把要发的东西填进去
 * 
 */
void cb_get_inputs(void){
    Obj.txcounter = Obj.rxcounter + 1U;
}