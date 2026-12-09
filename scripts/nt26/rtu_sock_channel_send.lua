--[[
  NT26-PRO 备选：用 AT 配好的 SOCK 通道发数据（rtu.socket_sync）

  适合：中心 IP/端口走 AT+SOCK 配置，脚本只负责组包发送。
  前置（示例通道 1 为 TCP）：
    AT+DTUTASK=... 把通道 1 配成 SOCK（以手册 DTUTASK 为准）
    AT+SOCK=1,"1.2.3.4",5000,0
    等通道上线后再跑脚本
]]

local rt = require("rt")
local rtu = require("rtu")

local CHANNEL = 1
local INTERVAL_MS = 10000
local PAYLOAD = "hello via sock channel\r\n"
-- 对应 AT 配置示例：AT+SOCK=1,"223.113.84.142",5820,0

while true do
    local online = rtu.state(CHANNEL)
    if online == true then
        local n = rtu.socket_sync(CHANNEL, PAYLOAD)
        print("[RTU] ch=" .. tostring(CHANNEL) .. " send_num=" .. tostring(n))
    else
        print("[RTU] ch=" .. tostring(CHANNEL) .. " offline")
    end
    rt.delay(INTERVAL_MS)
end
