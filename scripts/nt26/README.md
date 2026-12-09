# NT26-PRO Lua：固定 IP:端口发数据

对照手册：`tcp` 模块（独立连接）与 `rtu.socket_*`（走 AT+SOCK 通道）。

## 推荐：独立 TCP（改脚本里的 IP/端口即可）

文件：[`tcp_fixed_ip_send.lua`](./tcp_fixed_ip_send.lua)

1. 改脚本顶部 `HOST` / `PORT` / `INTERVAL_MS` / `PAYLOAD`（当前默认：`223.113.84.142:5820`）
2. 串口进 AT 模式，流式写入任务 1：

```text
AT+SCRIPTMAIN=1,"stream"
```

模块回 `>` 后，粘贴**整个** `tcp_fixed_ip_send.lua` 正文并发送。

3. 使能脚本任务：

```text
AT+SCRIPTCFG=1,"enable",1
```

4. 可选：读回确认

```text
AT+SCRIPTMAIN=1,"read"
AT+SCRIPTCFG=1?
```

说明：

- 必须有 `while true` 主循环（手册要求）
- `tcp.create` 最多 2 个实例；与 `AT+SOCK` 四路通道**互不透传**
- `open()` 返回值只表示 API 调用结果，真正连上靠 `wait_connect` / `status` / 回调 `connected`

## 备选：AT 配 SOCK + 脚本只发包

文件：[`rtu_sock_channel_send.lua`](./rtu_sock_channel_send.lua)

先配通道（示例）：

```text
AT+SOCK=1,"223.113.84.142",5820,0
```

（通道须已在 `AT+DTUTASK` 中设为 SOCK。）脚本用 `rtu.socket_sync(1, data)` 发送。

## 调试

- 打开脚本报错输出：`AT+DEVICECFG` 中 `evt_out.script_en=1`（以手册字段为准）
- 串口应能看到 `[TCP] connected` / `send ok` 等 `print` 日志
