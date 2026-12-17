-- PONG по мотивам программы Wendell Bitter (Apple II, 7/7/77).
-- Логика не зависит от платформы. Ядро даёт: rect, color, key, beep
-- и вызывает update(dt), draw(), mouse(x, y).
local W, TOP, TICK = 40, 8, 0.07   -- ширина поля, строки под счёт, период шага
local DIGITS = {[0]="111101101101111", "010110010010111", "111001111100111", "111001111001111",
  "101101111001001", "111100111001111", "111100111101111", "111001001001001",
  "111101111101111", "111101111001111"}

config = {size = 3, handball = false}  -- размер ракетки 0..5 и режим
state = {}                             -- текущая партия (глобально для тестов)
local s, clock = nil, 0
math.randomseed(os.time())

local function rnd(n) return math.random(0, n - 1) end
local function clamp(p) return math.max(0, math.min(p, 39 - config.size)) end

function reset()
  s = {sl = 0, sr = 0, over = false, last = 0, bx = 38, by = 20, dx = -1, vy = 1, p0 = 17, p1 = 17}
  state, clock = s, 0
end

local function move()
  s.by = s.by + s.vy
  if s.by <= 1 or s.by >= 38 then
    s.by = math.max(1, math.min(s.by, 38))
    s.vy = -s.vy
    beep()
  end
end

local function spin() s.vy = 4 - rnd(9) end

local function bounce(offset)
  if config.handball and s.dx > 0 then
    spin()
  else
    if config.size == 0 then s.vy = 3 - rnd(7)
    elseif offset < 3 then s.vy = 3 - offset
    else s.vy = 2 - offset end
    if s.dx < 0 then
      local speed = math.abs(s.vy)
      if speed == s.last then spin() end
      s.last = speed
    end
  end
  s.dx = -s.dx
  s.bx = s.bx + s.dx
  beep()
end

local function serve()
  if s.dx < 0 then s.sr = s.sr + 1; s.by = s.p1
  else s.sl = s.sl + 1; s.by = s.p0 end
  if config.handball then s.by = rnd(37) + 1 end
  s.bx = s.dx < 0 and 38 or 1
  s.vy = 1 - rnd(3)
  s.over = s.sl >= 15 or s.sr >= 15
  beep()
end

function step()  -- один шаг игры (клетка поля)
  s.p0, s.p1 = clamp(s.p0), clamp(s.p1)
  if s.over then return end
  if (s.dx < 0 and s.bx <= 1) or (s.dx > 0 and s.bx >= 38) then
    local y = s.by + s.vy
    if y < 0 or y > 39 then y = s.by end
    local offset = y - (s.dx < 0 and s.p0 or s.p1)
    if (config.handball and s.dx > 0) or (offset >= 0 and offset <= config.size) then
      s.by = y
      bounce(offset)
    else
      serve()
    end
  else
    s.bx = s.bx + s.dx
    move()
  end
end

local prev = {}
local function pressed(name)  -- срабатывает один раз при нажатии
  local down = key(name)
  local fresh = down and not prev[name]
  prev[name] = down
  return fresh
end

function update(dt)
  if pressed("r") then reset() end
  if pressed("h") then config.handball = not config.handball end
  for i = 1, 6 do
    if pressed(tostring(i)) then
      config.size = i - 1
      s.p0, s.p1 = clamp(s.p0), clamp(s.p1)  -- ракетка не должна выйти за поле
    end
  end
  clock = clock + dt
  while clock >= TICK do
    clock = clock - TICK
    if key("w") then s.p0 = s.p0 - 2 end
    if key("s") then s.p0 = s.p0 + 2 end
    if key("i") or key("Up") then s.p1 = s.p1 - 2 end
    if key("k") or key("Down") then s.p1 = s.p1 + 2 end
    step()
  end
end

function mouse(x, y)  -- координаты в клетках; левая половина - левая ракетка
  local p = math.max(0, math.min(math.floor(y) - TOP - config.size // 2, 39 - config.size))
  if x < W / 2 then s.p0 = p else s.p1 = p end
end

local function number(n, x)
  for i, d in ipairs(n > 9 and {n // 10, n % 10} or {n % 10}) do
    for j = 0, 14 do
      if DIGITS[d]:sub(j + 1, j + 1) == "1" then rect(x + (i - 1) * 4 + j % 3, 1 + j // 3, 1, 1) end
    end
  end
end

function draw()
  color(200, 60, 200)  -- стены
  rect(0, TOP, W, 1)
  rect(0, TOP + 39, W, 1)
  if config.handball then rect(39, TOP, 1, 40) end
  color(70, 100, 255)  -- ракетки
  rect(0, s.p0 + TOP, 1, config.size + 1)
  if not config.handball then rect(39, s.p1 + TOP, 1, config.size + 1) end
  color(255, 255, 255) -- мяч
  rect(s.bx, s.by + TOP, 1, 1)
  if s.over then color(255, 220, 0) end
  number(s.sl, 4)
  number(s.sr, 29)
end

reset()
