#pragma once
#ifndef __CMD_H__
#define __CMD_H__

//开始准备OCT采集命令
#define OCT_PRE_ACQ_CMD                   0x0100

//oct 模块开始采集命令
#define OCT_START_ACQ_CMD                   0x0101

//((short*)para)[1] = 0; 0 成功， -1           
//((short*)para)[2] = 0;  1 完成， 0 正在进行
//((int*)para)[2] = 0;
//oct 采集采图状态
#define OCT_STATE_ACQ_CMD                     0x0103

//启动OCT对焦
#define OCT_FOCUS_START_CMD                   0x0104

//查询OCT对焦状态
//((short*)para)[1] = 0; 0 成功， 1 进行中， 2 失败
#define OCT_FOCUS_STATE_CMD                   0x0105

//中断OCT对焦
#define OCT_FOCUS_STOP_CMD                    0x0106

#define OCT_START_ENFACE_ACQ_CMD			  0x0107
#define OCT_START_ENFACE_QUERY_CMD			  0x0108
#endif // !