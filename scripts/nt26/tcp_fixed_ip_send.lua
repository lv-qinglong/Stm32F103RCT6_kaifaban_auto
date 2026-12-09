--[[
  NT26-PRO 最小 Lua 示例：连固定 IP:端口，定时发一包数据

  依据手册：tcp 模块（独立于 AT+SOCK 四路通道，最多 2 个实例）
  - tcp.create / tcp_fd:open / wait_connect / send / send_async
  - 脚本必须有主循环，否则协程退出后任务结束

  用法：改下方 HOST / PORT / INTERVAL_MS / PAYLOAD，再按 README 写入 SCRIPTMAIN。
]]

local rt = require("rt")
local tcp = require("tcp")

-- ========= 改这里 =========
local HOST = "223.113.84.142"  -- 中心站 IP
local PORT = 5820              -- 端口
local INTERVAL_MS = 10000    -- 发送周期（毫秒）
local PAYLOAD = "hello nt26\r\n"  -- 要发的内容（ASCII）；二进制见文末注释
-- ==========================

local tcp_fd = nil

local function on_tcp(ev)
    if ev.event == "connected" then
        print("[TCP] connected")
    elseif ev.event == "disconnected" then
        print("[TCP] disconnected")
    elseif ev.event == "error" then
        print("[TCP] error")
    end
    -- 回调里勿做长延时；回包示例用异步发送
    if ev.data and tcp_fd then
        print("[TCP] recv len=" .. tostring(#ev.data))
        -- tcp_fd:send_async("ACK\r\n")
    end
end

local cfg = {
    ip = HOST,
    port = PORT,
    -- 下面参数一般不用改
    -- keepalive_enable = 1,
    -- reconnect_interval_ms = 5000,
    -- connect_timeout_ms = 10000,
}

local err
tcp_fd, err = tcp.create(on_tcp, cfg)
if not tcp_fd then
    print("[TCP] create fail: " .. tostring(err))
    while true do
        rt.delay(60000)
    end
end

print("[TCP] create ok, open " .. HOST .. ":" .. tostring(PORT))
local ok, msg = tcp_fd:open()
print("[TCP] open api=" .. tostring(ok) .. " msg=" .. tostring(msg))

local seq = 0
while true do
    -- open 是托管连接：真实结果看 status / wait_connect / 回调
    if not tcp_fd:status() then
        print("[TCP] not linked, wait_connect...")
        local linked = tcp_fd:wait_connect(15 * 1000)
        if not linked then
            print("[TCP] wait timeout, retry open")
            tcp_fd:open()
            rt.delay(2000)
        end
    else
        seq = seq + 1
        -- 可按需拼序号 / 时间，这里保持最简
        local frame = PAYLOAD
        -- 若要带序号：frame = string.format("seq=%d %s", seq, PAYLOAD)

        local sent, serr = tcp_fd:send(frame)
        if sent then
            print("[TCP] send ok seq=" .. tostring(seq))
        else
            print("[TCP] send fail: " .. tostring(serr))
        end
    end

    rt.delay(INTERVAL_MS)
end

--[[
二进制示例：
  local frame = string.char(0x7E, 0x01, 0x02, 0x03) .. "\r\n"
  tcp_fd:send(frame)

流式写入模组（推荐）：
  AT+SCRIPTMAIN=1,"stream"
  >   （等模块回 > 后再贴本文件全文）
  AT+SCRIPTCFG=1,"enable",1
]]
