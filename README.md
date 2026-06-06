# Linux 内核环形缓冲区字符设备驱动

## 一、项目说明

本项目为操作系统原理实验项目 4-2：Linux 内核环形缓冲区字符设备驱动。

实验通过 Linux 内核可加载模块实现一个字符设备 `/dev/ringbuf_dev`。用户空间程序 `writer` 负责向设备写入数据，`reader` 负责从设备读取数据，驱动程序在内核空间使用环形缓冲区暂存数据，实现基本的生产者—消费者模型。

## 二、实验环境

- 操作系统：Ubuntu 虚拟机
- Linux 内核版本：6.17.0-23-generic
- 编译工具：gcc、make
- 开发方式：Linux 内核模块 + 字符设备驱动

## 三、文件说明

```text
ringbuf_driver_project/
├── src/
│   ├── ringbuf_dev.c      内核环形缓冲区字符设备驱动程序
│   ├── Makefile           内核模块编译文件
│   ├── writer.c           用户空间写入测试程序
│   └── reader.c           用户空间读取测试程序
├── report/
│   └── 实验报告文档
└── README.md              项目说明文件
```

## 四、主要功能

1. 动态申请字符设备号；
2. 注册 `cdev` 字符设备；
3. 自动创建 `/dev/ringbuf_dev` 设备节点；
4. 在内核空间实现固定大小的环形缓冲区；
5. 支持用户空间程序写入字符串数据；
6. 支持用户空间程序读取字符串数据；
7. 使用互斥锁保护共享缓冲区；
8. 使用等待队列实现缓冲区为空时的阻塞读取；
9. 支持模块加载、测试和卸载。

## 五、编译与运行方法

### 1. 进入代码目录

```bash
cd src
```

### 2. 编译内核模块

```bash
make
```

编译成功后会生成 `ringbuf_dev.ko` 文件。

### 3. 加载驱动模块

```bash
sudo insmod ringbuf_dev.ko
```

查看模块是否加载成功：

```bash
lsmod | grep ringbuf_dev
```

查看设备节点：

```bash
ls /dev/ringbuf_dev
```

### 4. 编译用户空间测试程序

```bash
gcc writer.c -o writer
gcc reader.c -o reader
```

### 5. 运行测试程序

打开两个终端。

终端 1 运行 reader：

```bash
sudo ./reader
```

此时 reader 会等待数据输入。

终端 2 运行 writer：

```bash
sudo ./writer
```

根据提示输入测试字符串，writer 会将数据写入 `/dev/ringbuf_dev`，reader 会读取并打印该字符串。

### 6. 查看内核日志

```bash
sudo dmesg | tail
```

日志中可以看到模块加载、设备打开、数据写入、数据读取和设备关闭等信息。

### 7. 卸载驱动模块

```bash
sudo rmmod ringbuf_dev
```

检查模块是否卸载成功：

```bash
lsmod | grep ringbuf_dev
```

如果没有输出，说明模块已经卸载成功。

## 六、测试结果说明

测试过程中，`writer` 写入的数据能够被 `reader` 正确读取，且 `dmesg` 日志中显示写入字节数和读取字节数一致，说明环形缓冲区字符设备驱动的基本功能实现正确。

## 七、注意事项

1. 本项目需要在 Linux 环境下编译和运行；
2. 加载和卸载内核模块需要使用 `sudo` 权限；
3. `Makefile` 文件中的命令缩进必须使用 Tab，不能使用普通空格；
4. 如果修改了 `ringbuf_dev.c` 或 `Makefile`，需要重新执行 `make`；
5. 实验完成后建议使用 `sudo rmmod ringbuf_dev` 卸载模块，避免资源残留。

## 八、作者信息

- 姓名：余露洁
- 学号：1240210054
- 班级：计算机 243 班
- 实验名称：项目 4-2 Linux 内核环形缓冲区字符设备驱动
