/* gs-shot: runs a Game Boy Advance ROM with no window, on mGBA's library,
 * pressing buttons and saving screenshots as its arguments say. For checking
 * the expanded build (make gs-en) without a person at the emulator.
 *
 *   gs-shot ROM [--save FILE] STEP...
 *
 * Steps, in order:
 *   wait:N        run N frames with no button held
 *   peek:HEX[:N]  print N words of memory at an address
 *   pc:N          print the program counter on each of N frames
 *   watch:A:N     step N million instructions; print who changes the word at address A
 *   trap:N        step N million instructions; print the branches before a wild jump
 *   cycles:A:N    step N million instructions until the program is at address A (a
 *                 function's first instruction), then until it returns; print the cycles
 *                 the call took (a frame is 280,896) and the frames it ran over
 *   press:KEYS    hold KEYS (A B SELECT START RIGHT LEFT UP DOWN R L, joined
 *                 with +) for 4 frames, then release for 8
 *   hold:KEYS:N   hold KEYS for N frames
 *   shot:FILE     save the screen as a PNG
 *   mash:KEYS:N   press KEYS every 12 frames for N frames
 *
 * --save FILE keeps the cartridge's save in FILE, made if missing; without
 * it the save is lost when the run ends. */
#include <mgba/internal/arm/arm.h>
#include <mgba/core/core.h>
#include <mgba/core/timing.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <png.h>
#include <mgba-util/vfs.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void quiet(struct mLogger *logger, int category, enum mLogLevel level,
                  const char *format, va_list args) {
  (void)logger; (void)category; (void)level; (void)format; (void)args;
}
static struct mLogger gLogger = {.log = quiet};

static const char *const gKeyNames[] = {"A", "B", "SELECT", "START", "RIGHT",
                                        "LEFT", "UP", "DOWN", "R", "L"};

static unsigned parseKeys(const char *text) {
  unsigned keys = 0;
  char copy[64];
  char *name;
  snprintf(copy, sizeof copy, "%s", text);
  for (name = strtok(copy, "+"); name; name = strtok(NULL, "+")) {
    unsigned i, found = 0;
    for (i = 0; i < 10; i++)
      if (!strcmp(name, gKeyNames[i])) { keys |= 1u << i; found = 1; }
    if (!found) { fprintf(stderr, "gs-shot: no key named %s\n", name); exit(2); }
  }
  return keys;
}

static void run(struct mCore *core, unsigned keys, int frames) {
  core->setKeys(core, keys);
  while (frames-- > 0) core->runFrame(core);
}

static void shot(struct mCore *core, color_t *pixels, unsigned width,
                 unsigned height, const char *path) {
  png_image image;
  unsigned i;
  (void)core;
  /* mGBA's pixels are red, green, blue and an unused byte: make it opaque. */
  for (i = 0; i < width * height; i++) pixels[i] |= 0xff000000;
  memset(&image, 0, sizeof image);
  image.version = PNG_IMAGE_VERSION;
  image.width = width;
  image.height = height;
  image.format = PNG_FORMAT_RGBA;
  if (!png_image_write_to_file(&image, path, 0, pixels, 0, NULL)) {
    fprintf(stderr, "gs-shot: cannot write %s\n", path);
    exit(1);
  }
}

int main(int argc, char **argv) {
  struct mCore *core;
  color_t *pixels;
  unsigned width, height;
  int arg = 2;

  if (argc < 2) { fprintf(stderr, "usage: gs-shot ROM [--save FILE] STEP...\n"); return 2; }
  mLogSetDefaultLogger(&gLogger);
  core = mCoreFind(argv[1]);
  if (!core) { fprintf(stderr, "gs-shot: %s is not a ROM mGBA runs\n", argv[1]); return 1; }
  core->init(core);
  mCoreInitConfig(core, NULL);
  core->desiredVideoDimensions(core, &width, &height);
  pixels = calloc(width * height, sizeof(color_t));
  core->setVideoBuffer(core, pixels, width);
  if (!mCoreLoadFile(core, argv[1])) { fprintf(stderr, "gs-shot: cannot load %s\n", argv[1]); return 1; }
  if (arg + 1 < argc && !strcmp(argv[arg], "--save")) {
    struct VFile *save = VFileOpen(argv[arg + 1], O_CREAT | O_RDWR);
    if (!save) { fprintf(stderr, "gs-shot: cannot open %s\n", argv[arg + 1]); return 1; }
    core->loadSave(core, save);
    arg += 2;
  }
  core->reset(core);
  for (; arg < argc; arg++) {
    char step[256];
    char *kind, *first, *second;
    snprintf(step, sizeof step, "%s", argv[arg]);
    kind = strtok(step, ":");
    first = strtok(NULL, ":");
    second = strtok(NULL, ":");
    if (!kind || !first) { fprintf(stderr, "gs-shot: bad step %s\n", argv[arg]); return 2; }
    if (!strcmp(kind, "wait")) run(core, 0, atoi(first));
    else if (!strcmp(kind, "press")) { run(core, parseKeys(first), 4); run(core, 0, 8); }
    else if (!strcmp(kind, "hold") && second) run(core, parseKeys(first), atoi(second));
    else if (!strcmp(kind, "mash") && second) {
      int frames = atoi(second);
      unsigned keys = parseKeys(first);
      for (; frames > 0; frames -= 12) { run(core, keys, 4); run(core, 0, 8); }
    } else if (!strcmp(kind, "shot")) shot(core, pixels, width, height, first);
    else if (!strcmp(kind, "peek")) {
      /* peek:ADDRESS[:WORDS] prints memory, 32 bits at a time, in hex. */
      unsigned long address = strtoul(first, NULL, 16);
      int words = second ? atoi(second) : 1, n;
      printf("%08lx:", address);
      for (n = 0; n < words; n++) printf(" %08x", (unsigned)core->busRead32(core, address + 4 * n));
      printf("\n");
    } else if (!strcmp(kind, "poke") && second) {
      /* poke:ADDRESS:VALUE writes 16 bits of memory (hex). */
      core->busWrite16(core, strtoul(first, NULL, 16), strtoul(second, NULL, 16));
    } else if (!strcmp(kind, "pc")) {
      /* pc:N prints the program counter and link register on N frames. */
      int n;
      for (n = atoi(first); n > 0; n--) {
        struct ARMCore *cpu = core->cpu;
        printf("pc %08x lr %08x sp %08x r0 %08x r1 %08x r2 %08x r3 %08x\n", (unsigned)cpu->gprs[15], (unsigned)cpu->gprs[14], (unsigned)cpu->gprs[13], (unsigned)cpu->gprs[0], (unsigned)cpu->gprs[1], (unsigned)cpu->gprs[2], (unsigned)cpu->gprs[3]);
        run(core, 0, 1);
      }
    }
    else if (!strcmp(kind, "watch") && second) {
      /* watch:ADDRESS:N steps up to N million instructions and, when the word at ADDRESS
       * changes, prints where the program is and the return addresses on its stack. */
      unsigned long address = strtoul(first, NULL, 16);
      unsigned long limit = strtoul(second, NULL, 10) * 1000000ul, n;
      struct ARMCore *cpu = core->cpu;
      unsigned before = (unsigned)core->busRead32(core, address), i;
      for (n = 0; n < limit; n++) {
        core->step(core);
        if ((unsigned)core->busRead32(core, address) != before) {
          printf("watch %08lx: %08x to %08x at pc %08x lr %08x\n", address, before,
                 (unsigned)core->busRead32(core, address), (unsigned)cpu->gprs[15], (unsigned)cpu->gprs[14]);
          for (i = 0; i < 13; i++) printf("watch r%u %08x\n", i, (unsigned)cpu->gprs[i]);
          printf("watch stack %08x:", (unsigned)cpu->gprs[13]);
          for (i = 0; i < 200; i++) {
            unsigned word = (unsigned)core->busRead32(core, (unsigned)cpu->gprs[13] + 4 * i);
            if (word >> 24 == 8 || word >> 24 == 9) printf(" %08x", word);
          }
          printf("\n");
          break;
        }
      }
      if (n == limit) printf("watch: unchanged\n");
    }
    else if (!strcmp(kind, "cycles") && second) {
      /* cycles:ADDRESS:N times one call of the function at ADDRESS. */
      unsigned long address = strtoul(first, NULL, 16) & ~1ul;
      unsigned long limit = strtoul(second, NULL, 10) * 1000000ul, n;
      struct ARMCore *cpu = core->cpu;
      unsigned back = 0, depth = 0;
      long long total = 0;
      int32_t last = 0;
      unsigned long steps = 0;
      unsigned frame = 0;
      for (n = 0; n < limit; n++) {
        /* Between steps the program counter is one instruction past the one about to run. */
        unsigned at = ((unsigned)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2 : 4)) & ~1u;
        if (!back && at == address) {
          back = (unsigned)cpu->gprs[14] & ~1u;
          depth = (unsigned)cpu->gprs[13];
          last = mTimingCurrentTime(core->timing);
          frame = core->frameCounter(core);
        } else if (back && at == back && (unsigned)cpu->gprs[13] >= depth) {
          printf("cycles %08lx: %lld cycles, %lu instructions, over %u frame(s)\n", address, total, steps,
                 core->frameCounter(core) - frame + 1);
          break;
        }
        core->step(core);
        if (back) {
          /* (The clock is 32 bits and wraps; its steps are small.) */
          int32_t now = mTimingCurrentTime(core->timing);
          total += (int32_t)(now - last);
          last = now;
          steps++;
        }
      }
      if (n == limit) printf(back ? "cycles: not back\n" : "cycles: not reached\n");
    }
    else if (!strcmp(kind, "trap")) {
      /* trap:N steps up to N million instructions and, when the program counter leaves the
       * BIOS, RAM and the ROM, prints the last branches taken before it. */
      static unsigned ring[64][3];
      unsigned long limit = strtoul(first, NULL, 10) * 1000000ul, n;
      unsigned at = 0, last = 0;
      struct ARMCore *cpu = core->cpu;
      for (n = 0; n < limit; n++) {
        unsigned pc = (unsigned)cpu->gprs[15];
        if (pc - last > 8 && pc >= 0x08000000) {
          ring[at % 64][0] = last; ring[at % 64][1] = pc; ring[at % 64][2] = (unsigned)cpu->gprs[14];
          at++;
        }
        last = pc;
        if ((pc >= 0x4000 && pc < 0x02000000) || pc >= 0x0a000000) {
          unsigned i;
          for (i = at > 64 ? at - 64 : 0; i < at; i++)
            printf("trap from %08x to %08x lr %08x\n", ring[i % 64][0], ring[i % 64][1], ring[i % 64][2]);
          printf("trap stack %08x:", (unsigned)cpu->gprs[13]);
          for (i = 0; i < 160; i++) {
            unsigned word = (unsigned)core->busRead32(core, (unsigned)cpu->gprs[13] + 4 * i);
            if (word >> 24 == 8 || word >> 24 == 9) printf(" %08x", word);
          }
          printf("\n");
          for (i = 0; i < 13; i++) printf("trap r%u %08x\n", i, (unsigned)cpu->gprs[i]);
          break;
        }
        core->step(core);
      }
      if (n == limit) printf("trap: none\n");
    }
    else { fprintf(stderr, "gs-shot: bad step %s\n", argv[arg]); return 2; }
  }
  core->deinit(core);
  return 0;
}
