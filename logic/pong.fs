\ PONG по мотивам программы Wendell Bitter (Apple II, 7/7/77)
var bx  var by  var dx  var vy  var p0  var p1
var sl  var sr  var size  var handball  var last  var over?  var d

: clamp-pad   dup @ 0 < if 0 over ! then
              dup @ 39 size @ - > if 39 size @ - over ! then drop ;
: init    0 sl ! 0 sr ! 0 over? ! 0 last !  38 bx ! 20 by ! -1 dx ! 1 vy !
          17 p0 ! 17 p1 ! ;
: flip    0 vy @ - vy ! beep ;
: walls   by @ 2 < by @ 37 > or if
            by @ 1 < if 1 by ! then  by @ 38 > if 38 by ! then  flip then ;
: move    by @ vy @ + by !  walls ;
: aim     by @ vy @ + dup 0 < over 39 > or if drop by @ then ;
: pad     dx @ 0 < if p0 @ else p1 @ then ;
: wall?   handball @ dx @ 0 > and ;
: hit?    wall? aim pad - d !  d @ -1 > d @ size @ 1 + < and or ;
: angle   d @ 3 < if 3 d @ - else 2 d @ - then ;
: spin    4 9 rnd - vy ! ;
: english size @ 0 = if 3 7 rnd - vy ! else angle vy ! then ;
: left    dx @ 0 < if
            vy @ dup 0 < if 0 swap - then  dup last @ = if spin then  last ! then ;
: bounce  wall? if spin else english left then  0 dx @ - dx !  bx @ dx @ + bx !
          aim by !  beep ;
: serve   dx @ 0 < if 1 sr @ + sr !  p1 @ else 1 sl @ + sl !  p0 @ then  by !
          handball @ if 37 rnd 1 + by ! then
          dx @ 0 < if 38 else 1 then bx !  1 3 rnd - vy !  beep
          sl @ 14 > sr @ 14 > or if 1 over? ! then ;
: edge?   dx @ 0 < if bx @ 2 < else bx @ 37 > then ;
: step    p0 clamp-pad p1 clamp-pad
          over? @ 0 = if
            edge? if hit? if bounce else serve then
            else bx @ dx @ + bx ! move then
          then ;
