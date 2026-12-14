-- PONG по мотивам программы Wendell Bitter (Apple II, 7/7/77)
size = 3
handball = false

function init()
  sl = 0  sr = 0  over = false  last = 0
  bx = 38  by = 20  dx = -1  vy = 1
  p0 = 17  p1 = 17
end

function clamp(p)
  if p < 0 then return 0 elseif p > 39 - size then return 39 - size end
  return p
end

function move()
  by = by + vy
  if by <= 1 or by >= 38 then
    if by < 1 then by = 1 end
    if by > 38 then by = 38 end
    vy = -vy
    beep()
  end
end

function spin() vy = 4 - rnd(9) end

function bounce(offset)
  if handball and dx > 0 then
    spin()
  else
    if size == 0 then vy = 3 - rnd(7)
    elseif offset < 3 then vy = 3 - offset
    else vy = 2 - offset end
    if dx < 0 then
      local speed = vy
      if speed < 0 then speed = -speed end
      if speed == last then spin() end
      last = speed
    end
  end
  dx = -dx
  bx = bx + dx
  beep()
end

function serve()
  if dx < 0 then sr = sr + 1  by = p1
  else sl = sl + 1  by = p0 end
  if handball then by = rnd(37) + 1 end
  if dx < 0 then bx = 38 else bx = 1 end
  vy = 1 - rnd(3)
  over = sl >= 15 or sr >= 15
  beep()
end

function step()
  p0 = clamp(p0)
  p1 = clamp(p1)
  if over then return end
  if (dx < 0 and bx <= 1) or (dx > 0 and bx >= 38) then
    local y = by + vy
    if y < 0 or y > 39 then y = by end
    local pad = p1
    if dx < 0 then pad = p0 end
    local offset = y - pad
    if (handball and dx > 0) or (offset >= 0 and offset <= size) then
      by = y
      bounce(offset)
    else
      serve()
    end
  else
    bx = bx + dx
    move()
  end
end
