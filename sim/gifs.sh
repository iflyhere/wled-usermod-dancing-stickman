#!/bin/sh
# Renders the pictures of the README into docs/. Needs g++ and ffmpeg.
set -e
cd "$(dirname "$0")"
./build.sh film sheet
mkdir -p ../docs
fps=20

# leds <width> <height> <pixels per LED>: the filter that turns [show] into round LEDs
leds() {
  w=$(($1 * $3)) h=$(($2 * $3)) middle=$(echo "$3" | awk '{print ($1 - 1) / 2}')
  echo "color=black:s=${w}x${h}:r=$fps,format=gray,geq=lum='255*clip($3*0.58-hypot(mod(X\,$3)-$middle\,mod(Y\,$3)-$middle)\,0.12\,1)',trim=end_frame=1,loop=-1:1,format=gbrp[mask];
    [show]scale=${w}x${h}:flags=neighbor,format=gbrp[big];[big][mask]blend=all_mode=multiply:shortest=1"
}

# colours <n>: the filter that reduces the picture to n colours
colours() {
  echo "split[a][b];[a]palettegen=max_colors=$1:stats_mode=full[few];[b][few]paletteuse=dither=none:diff_mode=rectangle"
}

# gif <name> <options of film ...>
gif() {
  name=$1
  shift
  out/film "out/$name.rgb" --fps $fps "$@" 2> /dev/null
  ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 64x64 -r $fps -i "out/$name.rgb" \
    -filter_complex "[0]null[show];$(leds 64 64 5),$(colours 64)" -loop 0 "../docs/$name.gif"
}

# all moves next to each other, eight in a row
moves() {
  out/sheet out/moves.rgb --film 14.2857 --cols 8 --beats 8 2> /dev/null
  ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 512x320 -r 100/7 -i out/moves.rgb \
    -filter_complex "[0]scale=1024x640:flags=neighbor,$(colours 32)" -loop 0 ../docs/moves.gif
}

# all hats
hats() {
  : > out/hats.rgb
  for hat in 1 2 3 4 5 6 7 8 9 10 11 12; do
    out/film out/hat.rgb --skip 8 --seconds 0.05 --fps $fps --seed 5 --light 0.7 --hat $hat --at "-14:groove:32" 2> /dev/null
    cat out/hat.rgb >> out/hats.rgb
  done
  ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 64x64 -r $fps -i out/hats.rgb \
    -filter_complex "[0]crop=40:38:12:0,tile=6x2[show];$(leds 240 76 4)" -frames:v 1 ../docs/hats.png
}

gif stickman --seconds 14 --bpm 120 --energy 0.8 --seed 3 --hat 1 --at "0:moonwalk:8" --at "9:hat toss" --at "13:floss:4" \
  --at "17:backflip" --at "21:air guitar:4" --at "25:dab" &
gif crew --seconds 9 --bpm 126 --energy 0.8 --seed 8 --crew --hat 2 --palette 2 --body 00B4FF --at "0:letters:8" --at "7:running man:4" --at "11:splits" &
gif midnight --seconds 12 --bpm 124 --energy 0.8 --seed 5 --countdown 4 --fireworks 30 --number 2027 &
moves &
hats &
wait
ls -l ../docs | awk 'NR > 1 {printf "%-14s %.1f MB\n", $NF, $5 / 1e6}'
