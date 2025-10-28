# canopen_sdo_server

### 实验过程

+ 初始化系统和外设时钟及引脚定义
+ 初始化 TIM， FlexCAN 和 CANopenNode 协议栈
+ 启动 CAN 收发中断，启动 1ms 定时器，启动 CANopenNode 协议栈，CANopen 节点以 500 kbps的比特率上线
+ 同时请将 canopen_sdo_client 节点接入到同一个 CAN 网络中，并且同时上电

### 实验现象

节点上线向 CAN 网络发送节点上线报文：

| CAN-ID(hex) | Length | Data(hex) |
| :---------- | :----- | :-------- |
| 703         | 1      | 00        |

之后以 1000ms 的时间间隔向 CAN 网络发送节点心跳报文：

| CAN-ID(hex) | Length | Data(hex) |
| :---------- | :----- | :-------- |
| 703         | 1      | 05        |

当接收到 CANopen 网络中的 canopen_sdo_client 节点发送报文后处理该报文请求，


| CAN-ID(hex) | Length | Data(hex)               |
| :---------- | :----- | :---------------------- |
| 603         | 8      | 2B 17 10 00 E8 03 00 00 |


修改本节点的心跳间隔时间后回复SDO请求响应报文：

| CAN-ID(hex) | Length | Data(hex)               |
| :---------- | :----- | :---------------------- |
| 583         | 8      | 60 17 10 00 00 00 00 00 |
