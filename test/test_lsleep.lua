--test lsleep
local lsleep = require 'lsleep'

local sleep, usleep = lsleep.sleep, lsleep.usleep

-- os.clock() is wall-clock time on Windows, but CPU time everywhere else.
local now = package.config:sub(1, 1) == '\\' and os.clock
   or require 'system'.monotime

local passed, failed = 0, 0

local function report(ok, name, detail)
   print(('%-6s %-24s %s'):format(ok and 'ok' or 'FAILED', name, detail))
   if ok then passed = passed + 1 else failed = failed + 1 end
end

-- The clocks of Windows advance in steps of about 16 ms, and a busy system
-- wakes up late.
local function waits(expected, name, func, ...)
   local start = now()
   func(...)
   local time = now() - start
   report(time > expected - 0.02 and time < expected + 0.5, name,
          ('expected %.3f s, waited %.3f s'):format(expected, time))
end

local function refuses(name, func, ...)
   local ok, err = pcall(func, ...)
   report(not ok and tostring(err):find('number expected', 1, true) ~= nil,
          name, ok and 'no error' or tostring(err))
end

waits(1,    'sleep(1)',             sleep, 1)
waits(0.05, 'sleep(0.05)',          sleep, 0.05)
waits(1.25, 'sleep(1.25)',          sleep, 1.25)
waits(0.25, 'sleep("0.25")',        sleep, '0.25')
waits(0,    'sleep(0)',             sleep, 0)
waits(0,    'sleep(-1)',            sleep, -1)
waits(0,    'sleep(-math.huge)',    sleep, -math.huge)
waits(0.25, 'lsleep(0.25)',         lsleep, 0.25)
waits(0.25, 'lsleep:sleep(0.25)',   sleep, lsleep, 0.25)

waits(1,    'usleep(1000000)',      usleep, 1000000)
waits(0.05, 'usleep(50000)',        usleep, 50000)
waits(0.25, 'usleep(250000.5)',     usleep, 250000.5)
waits(0,    'usleep(0)',            usleep, 0)
waits(0,    'usleep(-1000000)',     usleep, -1000000)
waits(0.25, 'lsleep:usleep(250000)', usleep, lsleep, 250000)

-- 0.05 s is close to the step of the clock, 20 of them are not.
waits(1, '20 x sleep(0.05)', function()
   for _ = 1, 20 do sleep(0.05) end
end)

refuses('sleep()',      sleep)
refuses('sleep("x")',   sleep, 'x')
refuses('sleep(nil)',   sleep, nil)
refuses('lsleep()',     lsleep)
refuses('usleep()',     usleep)
refuses('usleep("x")',  usleep, 'x')

print(('%d passed, %d failed'):format(passed, failed))
os.exit(failed == 0)
