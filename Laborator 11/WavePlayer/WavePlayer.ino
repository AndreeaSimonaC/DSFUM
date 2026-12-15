#include <SPI.h>
#include <SD.h>
#include <TMRpcm.h>

TMRpcm player;
const byte cardPin = 4;
const byte speakerPin = 9;
const char playlist[] = "PLAYLIST.TXT";
char pathBuffer[80] = "/";
unsigned int trackCount = 0, current = 0;
bool playing = false, shuffleMode = false, mounted = false;

uint32_t readWordLE(File &file) {
  uint32_t result = 0;
  for (byte i = 0; i < 4; ++i) {
    int value = file.read();
    if (value < 0) return 0;
    result |= (uint32_t)value << (8 * i);
  }
  return result;
}

// Walk RIFF chunks so metadata does not count as music.
uint32_t durationSeconds(File &file) {
  if (file.size() < 12 || readWordLE(file) != 0x46464952UL) return 0;
  readWordLE(file);
  if (readWordLE(file) != 0x45564157UL) return 0;
  uint32_t rate = 0;
  while (file.size() - file.position() >= 8) {
    uint32_t tag = readWordLE(file);
    uint32_t length = readWordLE(file);
    uint32_t start = file.position();
    if (length > file.size() - start) break;
    if (tag == 0x20746D66UL && length >= 16) {
      if (!file.seek(start + 8)) break;
      rate = readWordLE(file);
    }
    if (tag == 0x61746164UL) return rate ? length / rate : 0;
    if (length + (length & 1) > file.size() - start ||
        !file.seek(start + length + (length & 1))) break;
  }
  return 0;
}

bool scan(File &directory, File &output) {
  size_t prefix = strlen(pathBuffer);
  bool complete = true;
  while (true) {
    File entry = directory.openNextFile();
    if (!entry) break;
    const char *name = entry.name();
    size_t end = prefix + strlen(name);
    if (end + (entry.isDirectory() ? 1 : 0) >= sizeof pathBuffer) {
      complete = false;
    } else {
      strcpy(pathBuffer + prefix, name);
      if (entry.isDirectory()) {
        strcat(pathBuffer, "/");
        if (!scan(entry, output)) complete = false;
      } else if (end >= 4 && !strcasecmp(pathBuffer + end - 4, ".WAV")) {
        uint32_t seconds = durationSeconds(entry);
        output.print(pathBuffer);
        output.print('|');
        output.println(seconds);
        if (output.getWriteError()) complete = false;
        else ++trackCount;
      }
    }
    entry.close();
    pathBuffer[prefix] = 0;
  }
  return complete;
}

void stopAudio() {
  playing = false;
  player.stopPlayback();
}

void rebuild() {
  stopAudio();
  current = trackCount = 0;
  if (SD.exists(playlist) && !SD.remove(playlist)) {
    Serial.println(F("Cannot replace playlist"));
    return;
  }
  File root = SD.open("/");
  File output = SD.open(playlist, FILE_WRITE);
  strcpy(pathBuffer, "/");
  bool complete = root && output && scan(root, output);
  root.close();
  output.close();
  if (!complete) Serial.println(F("Scan incomplete"));
  Serial.print(F("Tracks saved: "));
  Serial.println(trackCount);
}

// A playlist line contains an absolute path and a duration in seconds.
unsigned int readPlaylist(bool show, int requested) {
  File input = SD.open(playlist);
  if (!input) return 0;
  unsigned int count = 0;
  char row[94];
  while (input.available()) {
    size_t length = input.readBytesUntil('\n', row, sizeof(row) - 1);
    if (length && row[length - 1] == '\r') --length;
    row[length] = 0;
    char *separator = strrchr(row, '|');
    if (!separator || separator == row) continue;
    *separator++ = 0;
    if (strlen(row) >= sizeof pathBuffer) continue;
    if (show) {
      Serial.print(count + 1);
      Serial.print(F(". "));
      Serial.print(row);
      Serial.print(F(" - "));
      Serial.print(separator);
      Serial.println(F(" s"));
    }
    if (requested >= 0 && count == (unsigned int)requested) {
      strcpy(pathBuffer, row);
      ++count;
      break;
    }
    ++count;
  }
  input.close();
  return count;
}

void startTrack(unsigned int index) {
  stopAudio();
  if (index >= trackCount || readPlaylist(false, index) != index + 1) {
    Serial.println(F("Track missing. Run MAKE"));
    return;
  }
  current = index;
  player.play(pathBuffer);
  playing = player.isPlaying();
  Serial.print(playing ? F("Playing: ") : F("Cannot play: "));
  Serial.println(pathBuffer);
}

void advanceTrack() {
  if (!trackCount) return;
  unsigned int step = shuffleMode && trackCount > 1 ? random(1, trackCount) : 1;
  startTrack((current + step) % trackCount);
}

void handleCommand(char *command) {
  if (!strcasecmp(command, "MAKE")) { rebuild(); return; }
  if (!strcasecmp(command, "STOP")) {
    stopAudio();
    Serial.println(F("Playback stopped"));
    return;
  }
  if (!strcasecmp(command, "LIST")) {
    if (!readPlaylist(true, -1)) Serial.println(F("Playlist empty"));
    return;
  }
  if (!trackCount) { Serial.println(F("Run MAKE first")); return; }
  if (!strcasecmp(command, "PLAY 0") || !strcasecmp(command, "PLAY 1")) {
    shuffleMode = command[5] == '1';
    startTrack(shuffleMode ? random(trackCount) : 0);
  } else if (!strcasecmp(command, "NEXT")) advanceTrack();
  else if (!strcasecmp(command, "PREV"))
    startTrack(current ? current - 1 : trackCount - 1);
  else Serial.println(F("Unknown command"));
}

void setup() {
  Serial.begin(9600);
  player.speakerPin = speakerPin;
  mounted = SD.begin(cardPin);
  if (!mounted) { Serial.println(F("SD initialization failed")); return; }
  randomSeed(analogRead(A0));
  player.setVolume(5);
  trackCount = readPlaylist(false, -1);
  Serial.println(F("WAV player ready"));
}

void loop() {
  if (!mounted) return;
  static char command[16];
  static byte used = 0;
  static bool overflow = false;
  while (Serial.available()) {
    char key = Serial.read();
    if (key == '\r') continue;
    if (key == '\n') {
      command[used] = 0;
      if (overflow) Serial.println(F("Command too long"));
      else if (used) handleCommand(command);
      overflow = false;
      used = 0;
    } else if (used < sizeof(command) - 1) command[used++] = key;
    else overflow = true;
  }
  if (playing && !player.isPlaying()) advanceTrack();
}
