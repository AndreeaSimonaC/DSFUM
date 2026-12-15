#include <SPI.h>
#include <SdFat.h>

SdFat card;
const byte chipSelect = 4;
const byte capacity = 80;
char folder[capacity] = "/";
char commandLine[capacity], sourcePath[capacity], targetPath[capacity];
bool ready = false;

bool appendName(char *path, const char *name) {
  size_t used = strlen(path);
  if (used + (used > 1) + strlen(name) >= capacity) return false;
  if (used > 1) strcat(path, "/");
  strcat(path, name);
  return true;
}

// Resolve one component at a time. Never use a truncated path.
bool resolve(char *input, char *result) {
  if (!input || !*input) return false;
  strcpy(result, *input == '/' ? "/" : folder);
  for (char *part = strtok(input, "/"); part; part = strtok(NULL, "/")) {
    if (!strcmp(part, ".")) continue;
    if (!strcmp(part, "..")) {
      char *slash = strrchr(result, '/');
      if (slash == result) result[1] = 0;
      else *slash = 0;
    } else if (!appendName(result, part)) return false;
  }
  return true;
}

byte crcStep(byte remainder, byte bitValue) {
  byte next = (remainder << 1) | bitValue;
  return (next & 16) ? next ^ 0x17 : next;
}

bool checksum(SdFile &file) {
  byte remainder = 0;
  while (file.curPosition() < file.fileSize()) {
    int value = file.read();
    if (value < 0) return false;
    for (int bitIndex = 7; bitIndex >= 0; --bitIndex)
      remainder = crcStep(remainder, (value >> bitIndex) & 1);
  }
  // Append four zero bits for the degree-four generator.
  for (byte i = 0; i < 4; ++i) remainder = crcStep(remainder, 0);
  Serial.print(F("CRC-4: 0x"));
  Serial.println(remainder, HEX);
  return true;
}

uint32_t littleEndian(const byte *data, byte count) {
  uint32_t value = 0;
  while (count) value = (value << 8) | data[--count];
  return value;
}

char pixelSymbol(const byte *pixel) {
  const char symbols[] = "x@-+$%^&*;/ ?#~.";
  int best = 1000;
  byte match = 0;
  for (byte i = 0; i < 16; ++i) {
    int distance = 0;
    for (byte channel = 0; channel < 3; ++channel) {
      int level = (i & (1 << channel)) ? (i < 8 ? 128 : 255) : 0;
      if (i == 7) level = 192;
      if (i == 8) level = 128;
      distance += abs(level - pixel[channel]);
    }
    if (distance / 3 < best) {
      best = distance / 3;
      match = i;
    }
  }
  return symbols[match];
}

bool drawBitmap(SdFile &file) {
  byte header[34];
  if (file.read(header, sizeof header) != sizeof header ||
      header[0] != 'B' || header[1] != 'M' ||
      littleEndian(header + 14, 4) < 40 ||
      littleEndian(header + 26, 2) != 1 ||
      littleEndian(header + 28, 2) != 24 ||
      littleEndian(header + 30, 4)) return false;

  uint32_t offset = littleEndian(header + 10, 4);
  uint32_t width = littleEndian(header + 18, 4);
  int32_t height = littleEndian(header + 22, 4);
  if (!width || width > 0x55555554UL || !height ||
      offset < 54 || offset > file.fileSize()) return false;
  uint32_t rows = height < 0 ? 0UL - (uint32_t)height : height;
  uint32_t stride = (width * 3 + 3) & ~3UL;
  if (rows > (file.fileSize() - offset) / stride) return false;

  // Terminal characters are taller than they are wide.
  for (uint32_t y = 0; y < rows; y += 2) {
    uint32_t row = height > 0 ? rows - 1 - y : y;
    if (!file.seekSet(offset + row * stride)) return false;
    for (uint32_t x = 0; x < width; ++x) {
      byte pixel[3];
      if (file.read(pixel, 3) != 3) return false;
      Serial.write(pixelSymbol(pixel));
    }
    Serial.println();
  }
  return true;
}

bool searchFolder(char *path, const char *wanted) {
  SdFile directory, entry;
  if (!directory.open(path, O_RDONLY)) return false;
  size_t savedLength = strlen(path);
  bool complete = true;
  while (entry.openNext(&directory, O_RDONLY)) {
    bool nested = entry.isDir();
    bool valid = entry.getName(targetPath, capacity);
    entry.close();
    if (!valid || !strcmp(targetPath, ".") || !strcmp(targetPath, "..")) continue;
    if (!appendName(path, targetPath)) { complete = false; continue; }
    if (nested) {
      if (!searchFolder(path, wanted)) complete = false;
    } else if (!strcasecmp(targetPath, wanted)) Serial.println(path);
    path[savedLength] = 0;
  }
  directory.close();
  return complete;
}

char *skipSpaces(char *text) {
  while (*text == ' ') ++text;
  return text;
}

bool saveText(char *args) {
  if (*args != '"') return false;
  char *end = strrchr(++args, '"');
  if (!end) return false;
  *end = 0;
  char *arrow = skipSpaces(end + 1);
  if (*arrow != '>' || !resolve(skipSpaces(arrow + 1), sourcePath)) return false;
  SdFile output;
  if (!output.open(sourcePath, O_CREAT | O_WRONLY | O_TRUNC)) return false;
  size_t length = strlen(args);
  bool written = output.write((const byte *)args, length) == length;
  return output.close() && written;
}

bool copyFile(char *args) {
  char *dest = strchr(args, ' ');
  if (!dest) return false;
  *dest++ = 0;
  if (!resolve(args, sourcePath) || !resolve(skipSpaces(dest), targetPath)) return false;
  SdFile input, output;
  if (output.open(targetPath, O_RDONLY)) {
    bool directory = output.isDir();
    output.close();
    if (directory && !appendName(targetPath, strrchr(sourcePath, '/') + 1)) return false;
  }
  if (!strcasecmp(sourcePath, targetPath) || !input.open(sourcePath, O_RDONLY)) return false;
  // Exclusive creation protects existing files, including FAT aliases.
  if (input.isDir() || !output.open(targetPath, O_CREAT | O_EXCL | O_WRONLY)) {
    input.close();
    return false;
  }
  byte block[32];
  bool ok = true;
  while (input.curPosition() < input.fileSize()) {
    int count = input.read(block, sizeof block);
    if (count <= 0 || output.write(block, count) != (size_t)count) {
      ok = false;
      break;
    }
  }
  input.close();
  ok = output.close() && ok;
  if (!ok) card.remove(targetPath);
  return ok;
}

bool execute(char *line) {
  char *args = strchr(line, ' ');
  if (args) { *args++ = 0; args = skipSpaces(args); }
  if (!strcasecmp(line, "ls")) {
    SdFile dir;
    if (!dir.open(folder, O_RDONLY)) return false;
    dir.ls(&Serial, LS_DATE | LS_SIZE);
    dir.close();
    return true;
  }
  if (!args || !*args) return false;
  if (!strcasecmp(line, "echo")) return saveText(args);
  if (!strcasecmp(line, "cp")) return copyFile(args);
  if (!strcasecmp(line, "find")) {
    strcpy(sourcePath, folder);
    return searchFolder(sourcePath, args);
  }
  if (!resolve(args, sourcePath)) return false;
  if (!strcasecmp(line, "mkdir")) return card.mkdir(sourcePath);
  if (!strcasecmp(line, "rmdir"))
    return strcmp(sourcePath, "/") && strcasecmp(sourcePath, folder) && card.rmdir(sourcePath);

  SdFile file;
  if (!file.open(sourcePath, O_RDONLY)) return false;
  bool ok = false;
  if (!strcasecmp(line, "cd") && file.isDir()) {
    strcpy(folder, sourcePath);
    Serial.println(folder);
    ok = true;
  } else if (!file.isDir() && !strcasecmp(line, "crc")) ok = checksum(file);
  else if (!file.isDir() && !strcasecmp(line, "cat")) {
    const char *ext = strrchr(sourcePath, '.');
    if (ext && !strcasecmp(ext, ".bmp")) ok = drawBitmap(file);
    else {
      int value;
      while ((value = file.read()) >= 0) Serial.write(value);
      Serial.println();
      ok = file.curPosition() == file.fileSize();
    }
  }
  file.close();
  return ok;
}

void setup() {
  Serial.begin(9600);
  ready = card.begin(chipSelect);
  Serial.println(ready ? F("Card shell ready") : F("SD initialization failed"));
}

void loop() {
  static byte used = 0;
  static bool overflow = false;
  if (!ready || !Serial.available()) return;
  char key = Serial.read();
  if (key == '\r') return;
  if (key != '\n') {
    if (used < capacity - 1) commandLine[used++] = key;
    else overflow = true;
    return;
  }
  while (used && commandLine[used - 1] == ' ') --used;
  commandLine[used] = 0;
  if (overflow) Serial.println(F("Line too long"));
  else if (used) Serial.println(execute(skipSpaces(commandLine)) ? F("OK") : F("Command failed"));
  used = 0;
  overflow = false;
}
