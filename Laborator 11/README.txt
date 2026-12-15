Lab 11 | Arduino Uno | 9600 baud | LF or CRLF
Upload one sketch at a time. Use an SPI SD module with CS on D4.
CardShell uses SdFat (SdFile API). WavePlayer uses Arduino SD and TMRpcm,
with audio on D9. Use short 8.3 file names and shallow folders on Uno.
For playback, try mono 8-bit PCM WAV files at 16000 Hz.

PC console (close Serial Monitor first)
  py -m pip install pyserial
  py console.py COM3
Replace COM3 with your board's port. Type EXIT to close the console.

Exercise 1 | CardShell
Try these commands on a test card with unused names.
  mkdir demo
  cd demo
  echo "Hello from Arduino" > note.txt
  ls
  cat note.txt
  crc note.txt
  cd ..
  mkdir backup
  cp demo/note.txt backup
  find note.txt
  mkdir empty
  rmdir empty
  cat /heart.bmp

echo replaces the target. cp requires a new destination file and paths
without spaces. rmdir removes empty directories. ls uses SdFat LS_DATE
and LS_SIZE (modification date, not guaranteed creation date).
BMP input must be uncompressed 24-bit. Maximum line and path: 79 bytes.
Deep recursive searches can exhaust Uno SRAM.

Exercise 2 | WavePlayer
  MAKE    Rebuild /PLAYLIST.TXT from WAV files, replacing the old list
  LIST    Print paths and durations in whole seconds
  PLAY 0  Start sequential playback
  PLAY 1  Start random playback
  NEXT    Advance, respecting shuffle
  PREV    Go to the previous playlist index
  STOP    Stop playback
