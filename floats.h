/* Kotlin Float operands are rounded at each arithmetic step, including
 * intermediate values that later participate in a Double expression. */
static Text float_operation(Parser *p, Text x, Text op, Text y, Numeric left,
                            Numeric right) {
  if (left == INTEGER || left == WIDE_INTEGER) {
    x = fmt(p, "Math.fround(%s)", x);
  }
  if (right == INTEGER || right == WIDE_INTEGER) {
    y = fmt(p, "Math.fround(%s)", y);
  }
  if (op[1] == '=') {
    return fmt(p, "(%s=Math.fround(%s %c %s))", x, x, op[0], y);
  }
  return fmt(p, "Math.fround(%s %s %s)", x, op, y);
}

/* A Float needs the shortest decimal that survives a binary32 round trip.
 * JVM notation keeps a fractional digit and switches to E outside [1e-3,1e7). */
static const char kotlin_real_support[] =
    "function $kReal(x:any,single:boolean):string{"
    "if(typeof x!=='number'||!Number.isFinite(x))return String(x);"
    "if(x===0)return 1/x<0?'-0.0':'0.0';"
    "if(single){for(let digits=2;digits<=9;digits++){"
    "const rounded=Number(x.toPrecision(digits));"
    "if(Math.fround(rounded)===x){x=rounded;break;}}}"
    "if(Math.abs(x)>=0.001&&Math.abs(x)<10000000)"
    "return String(x)+(Number.isInteger(x)?'.0':'');"
    "const parts=x.toExponential().split('e');"
    "return parts[0]+(parts[0].includes('.')?'':'.0')+'E'+Number(parts[1]);}\n";

static Text real_text(Parser *p, Text x, Numeric kind) {
  p->real_text = 1;
  return fmt(p, "$kReal(%s,%s)", x, kind == SINGLE ? "true" : "false");
}

/* Resolve the same calls for imports and fully qualified kotlin.math names. */
static Text math_call(Parser *p, Text n, Numeric *kind) {
  static Text const names[] = {
      "abs",  "sqrt",  "sin",   "cos",  "tan",      "floor", "ceil",  "exp",
      "min",  "max",   "log10", "log2", "sign",     "round", "asin",  "acos",
      "atan", "atan2", "hypot", "ln",   "truncate", "acosh", "asinh", "atanh",
      "cbrt", "cosh",  "sinh",  "tanh", "expm1",    "ln1p",  "log",   NULL};
  if (!strcmp(n, "PI") || !strcmp(n, "E")) {
    *kind = FLOATING;
    return fmt(p, "Math.%s", n);
  }
  for (int i = 0; names[i]; i++) {
    if (strcmp(names[i], n) || !at(p, "(")) {
      continue;
    }
    need(p, "(");
    Numeric first;
    Text args = typed_expr(p, 0, &first);
    while (take(p, ",") && !at(p, ")")) {
      Numeric other;
      Text arg = typed_expr(p, 0, &other);
      args = fmt(p, "%s,%s", args, arg);
      if (other > first) {
        first = other;
      }
    }
    need(p, ")");
    int integral = !strcmp(n, "abs") || !strcmp(n, "min") || !strcmp(n, "max");
    *kind = integral || first == SINGLE ? first : FLOATING;
    Text method = !strcmp(n, "ln") ? "log" : !strcmp(n, "truncate") ? "trunc" : n;
    if (!strcmp(n, "ln1p")) {
      method = "log1p";
    }
    Text value = fmt(p, "Math.%s(%s)", method, args);
    if (!strcmp(n, "log")) {
      value = fmt(p,
                  "((x:number,base:number)=>base<=0||base===1?NaN:Math.log(x)/"
                  "Math.log(base))(%s)",
                  args);
    }
    if (!strcmp(n, "atanh")) {
      value = fmt(
          p,
          "((x:number)=>{const a=Math.abs(x);if(a<0.0001220703125)return "
          "a>1.4901161193847656e-8?x+x*x*x/3:x;return Math.log((1+x)/(1-x))/2;})(%s)",
          args);
    }
    /* MathJVM.kt computes the quotient in Double before narrowing to Float. */
    if (!strcmp(n, "log2")) {
      value = fmt(p, "(Math.log(%s)/Math.log(2))", args);
    }
    if (!strcmp(n, "round")) {
      value = fmt(p,
                  "(($x:number)=>{const r=Math.round($x);return "
                  "r-$x===0.5&&r%%2!==0?r-1:r;})(%s)",
                  args);
    }
    if (*kind == INTEGER && !strcmp(n, "abs")) {
      return fmt(p, "(%s|0)", value);
    }
    return *kind == SINGLE ? fmt(p, "Math.fround(%s)", value) : value;
  }
  return NULL;
}
