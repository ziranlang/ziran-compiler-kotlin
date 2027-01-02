/* The table of the JDK with one record of 44 digits for each range of characters. */
static const char *character_ranges(Parser *p, const char **end) {
  size_t length;
  const char *text = frontend_read_source(
      p->frontend,
      fmt(p, "%s/src/compiler/shared/jvm/character_ranges.ts", p->compiler_root),
      &length);
  text = strchr(text, '"');
  *end = text ? strchr(text + 1, '"') : NULL;
  if (!*end) {
    source_error(p->src, p->start, "invalid character range data");
  }
  return text + 1;
}

/* Kotlin/JVM Char uses one UTF-16 unit. Pack the JDK range flags into
 * printable nibbles so the image only carries the requested predicate. */
static Text character_predicate(Parser *p, Text name, unsigned mask) {
  enum { units = 65536, width = 44 };

  char *bits = source_alloc(p->src->arena, units / 4 + 1);
  memset(bits, 'A', units / 4);
  bits[units / 4] = 0;
  const char *limit, *record = character_ranges(p, &limit);
  unsigned start = 0, flags = 0;
  while (start < units) {
    unsigned end, next_flags;
    if (record + width > limit || sscanf(record, "%6x%6x", &end, &next_flags) != 2 ||
        end < start) {
      source_error(p->src, p->start, "invalid character range data");
    }
    if (end > units) {
      end = units;
    }
    if (flags & mask) {
      for (unsigned u = start; u < end; u++) {
        bits[u >> 2] += 1 << (u & 3);
      }
    }
    start = end;
    flags = next_flags;
    record += width;
  }
  return fmt(p,
             "const $%sBits=\"%s\";\n"
             "function $%s(c:string):boolean{const u=c.charCodeAt(0);"
             "return (($%sBits.charCodeAt(u>>>2)-65)&(1<<(u&3)))!==0;}\n",
             name, bits, name, name);
}
