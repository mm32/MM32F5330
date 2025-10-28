# co_pdo_tpdo

### 实验过程

+ 初始化系统和外设时钟及引脚定义
+ 初始化 TIM， FlexCAN 和 CANopenNode 协议栈
+ 启动 CAN 收发中断，启动 1ms 定时器，启动 CANopenNode 协议栈，CANopen 节点以 500 kbps的比特率上线
+ 同时请将 co_pdo_rpdo 节点上电并接入到同一个 CAN 网络中

### 实验现象

节点上线向 CAN 网络发送节点上线报文：

| CAN-ID(hex) | Length | Data(hex) |
| :---------- | :----- | :-------- |
| 708         | 1      | 00        |

之后以 1000ms 的时间间隔向 CAN 网络发送节点心跳报文：

| CAN-ID(hex) | Length | Data(hex) |
| :---------- | :----- | :-------- |
| 708         | 1      | 05        |

和当前按键状态报文：

| CAN-ID(hex) | Length | Data(hex) |
| :---------- | :----- | :-------- |
| 188         | 1      | 01        |

且当定义的按键被按下时向 CANopen 网络中的 co_pdo_rpdo 节点发送当前按键状态报文：

| CAN-ID(hex) | Length | Data(hex) |
| :---------- | :----- | :-------- |
| 188         | 1      | 00        |
