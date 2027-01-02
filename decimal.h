/* Character.digit(char, radix) accepts BMP decimal digits. Reuse the JDK table
 * from characters.h, retaining only the zero of each ten-character block. */
static Text decimal_parser(Parser *p) {
  Text zeros = "";
  const char *limit, *record = character_ranges(p, &limit);
  for (;;) {
    unsigned code, flags, value;
    if (record + 44 > limit ||
        sscanf(record, "%6x%6x%*4x%8x", &code, &flags, &value) != 3) {
      source_error(p->src, p->start, "invalid decimal character data");
    }
    if (code >= 65536) {
      break;
    }
    if ((flags & 4) && !value && code != '0') {
      zeros = fmt(p, "%s%s%u", zeros, *zeros ? "," : "", code);
    }
    record += 44;
  }
  /* Check magnitude in two exact base-10^9 limbs before conversion to the
   * normalized number type. Adjacent Long limits round to the same double. */
  return fmt(
      p,
      "const $digitZeros=[%s];\n"
      "function $decimal(s:string,wide:boolean,radix:number=10):number|null{"
      "if(radix<2||radix>36)throw {$exception:'IllegalArgumentException'};"
      "if(s.length===0)return null;"
      "const sign=s.charCodeAt(0);const neg=sign===45;"
      "let i=neg||sign===43?1:0;if(i===s.length)return null;"
      "const maxHi=wide?9223372036:2;const maxLo=(wide?854775807:147483647)+(neg?1:0);"
      "let hi=0;let lo=0;"
      "for(;i<s.length;i++){const c=s.charCodeAt(i);let d=c-48;"
      "if(c>=65&&c<=90)d=c-55;else if(c>=97&&c<=122)d=c-87;"
      "else if(c>=65313&&c<=65338)d=c-65303;else if(c>=65345&&c<=65370)d=c-65335;"
      "else if(d<0||d>9){d=-1;for(const z of "
      "$digitZeros){if(c>=z&&c<z+10){d=c-z;break;}}"
      "}if(d<0||d>=radix)return null;"
      "lo=lo*radix+d;hi=hi*radix+Math.floor(lo/1000000000);lo=lo%%1000000000;"
      "if(hi>maxHi||(hi===maxHi&&lo>maxLo))return null;}"
      "const value=hi*1000000000+lo;return neg&&value!==0?-value:value;}\n",
      zeros);
}
