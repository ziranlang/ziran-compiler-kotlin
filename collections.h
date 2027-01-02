/* Terminal operations traverse sequences once. For a list, array or text,
 * last-match predicates start at the end, preserving callback order. */
static Text collection_predicate(Parser *p, Text x, Text n, Numeric *kind) {
  int last = !strcmp(n, "last") || !strcmp(n, "lastOrNull") || !strcmp(n, "findLast");
  int single = !strcmp(n, "single") || !strcmp(n, "singleOrNull");
  int index = !strcmp(n, "indexOfLast");
  if (last || single || index || !strcmp(n, "find")) {
    Text pred = at(p, "{") ? named_lambda(p, 0, n) : arguments(p);
    Text missing = !strncmp(n, "find", 4) || strstr(n, "OrNull")
                       ? "return null;"
                       : "throw {$exception:'NoSuchElementException'};";
    if (index) {
      *kind = INTEGER;
    }
    Text hit = index ? "i" : "v";
    Text test = *pred ? pred : "(v:any)=>true";
    if (last || index) {
      return fmt(
          p,
          "((xs:any,f:any)=>{if(typeof xs==='string'||Array.isArray(xs)){"
          "for(let i=xs.length-1;i>=0;i--){const v=xs[i];if(f(v))return %s;}"
          "}else{let found=false,result:any=null,i=0;for(const v of xs){"
          "if(f(v)){result=%s;found=true;}i++;}if(found)return result;}%s})(%s,%s)",
          hit, hit, index ? "return -1;" : missing, x, test);
    }
    if (single) {
      return fmt(p,
                 "((xs:any,f:any)=>{let found=false,result:any=null;for(const v of xs){"
                 "if(f(v)){if(found){%s}result=v;found=true;}}if(found)return "
                 "result;%s})(%s,%s)",
                 strstr(n, "OrNull") ? "return null;"
                                     : "throw {$exception:'IllegalArgumentException'};",
                 missing, x, test);
    }
    return fmt(
        p, "((xs:any,f:any)=>{for(const v of xs)if(f(v))return v;return null;})(%s,%s)",
        x, test);
  }
  int drop = !strcmp(n, "dropWhile") || !strcmp(n, "dropLastWhile");
  int take_part = !strcmp(n, "takeWhile") || !strcmp(n, "takeLastWhile");
  if (drop || take_part) {
    Text pred = at(p, "{") ? named_lambda(p, 0, n) : arguments(p);
    int reverse = strstr(n, "Last") != NULL;
    p->equality_used = 1;
    return carry_element(p, x,
                         fmt(p,
                             "((xs:any,f:any)=>{if(typeof "
                             "xs!=='string'&&!Array.isArray(xs))return xs.%s(f);"
                             "%s const result=xs.slice(%s);return typeof "
                             "xs==='string'?result:$kList(result);})(%s,%s)",
                             n,
                             reverse ? "let i=xs.length;while(i>0&&f(xs[i-1]))i--;"
                                     : "let i=0;while(i<xs.length&&f(xs[i]))i++;",
                             drop != reverse ? "i" : "0,i", x, pred));
  }
  if (!strcmp(n, "filterNot") ||
      (!strcmp(n, "filter") && string_receiver(p, x) && at(p, "{"))) {
    Text pred = at(p, "{") ? named_lambda(p, 0, n) : arguments(p);
    p->equality_used = 1;
    return carry_element(
        p, x,
        fmt(p,
            "((xs:any,f:any)=>{const out=$kMapReceiver(xs).filter((v:any)=>%sf(v));"
            "return typeof xs==='string'?out.join(''):$mappedList(out);})(%s,%s)",
            !strcmp(n, "filterNot") ? "!" : "", x, pred));
  }
  return NULL;
}

static Text collection_method(Parser *p, Text x, Text n, Text a) {
  if (!strcmp(n, "elementAt") || !strcmp(n, "elementAtOrNull")) {
    return fmt(
        p,
        "((xs:any,i:number)=>{if(i>=0){if(typeof xs==='string'||Array.isArray(xs)){"
        "if(i<xs.length)return xs[i];}else{for(const v of xs)if(i--===0)return "
        "v;}}%s})(%s,%s)",
        strstr(n, "OrNull") ? "return null;"
                            : "throw {$exception:'IndexOutOfBoundsException'};",
        x, a);
  }
  if (!*a && !strncmp(n, "component", 9) && n[9] >= '1' && n[9] <= '5' && !n[10]) {
    return fmt(
        p,
        "((xs:any)=>{if(!Array.isArray(xs))return xs.%s();if(xs.length<=%d)throw "
        "{$exception:'IndexOutOfBoundsException'};return xs[%d];})(%s)",
        n, n[9] - '1', n[9] - '1', x);
  }
  if (!*a && !strcmp(n, "asIterable")) {
    return fmt(p, "((xs:any)=>typeof xs==='string'?xs.split(''):xs)(%s)", x);
  }
  if (!*a && !strcmp(n, "asList")) {
    p->equality_used = 1;
    return collection_result(p, &p->list_expressions, fmt(p, "(%s)", x));
  }
  if (!*a && !strcmp(n, "toTypedArray")) {
    return fmt(p, "[...%s]", x);
  }
  if (!*a && !strcmp(n, "reversedArray")) {
    return fmt(p, "%s.slice().reverse()", x);
  }
  if (!strcmp(n, "copyOfRange")) {
    return fmt(
        p,
        "((xs:any,from:number,to:number)=>{"
        "if(from>to)throw {$exception:'IllegalArgumentException'};"
        "if(from<0||to>xs.length)throw {$exception:'IndexOutOfBoundsException'};return "
        "xs.slice(from,to);})(%s,%s)",
        x, a);
  }
  if (!strcmp(n, "slice") || !strcmp(n, "sliceArray") ||
      (!strcmp(n, "substring") && !strncmp(a, "$kotlinRange(", 13))) {
    p->equality_used = 1;
    return fmt(
        p,
        "((xs:any,indices:any):any=>{const result:any[]=[];for(const i of indices){"
        "if(i<0||i>=xs.length)throw "
        "{$exception:'IndexOutOfBoundsException'};result.push(xs[i]);}"
        "return typeof xs==='string'?result.join(''):%s;})(%s,%s)",
        !strcmp(n, "slice") ? "$kList(result)" : "result", x, a);
  }
  if (!*a && (!strcmp(n, "sorted") || !strcmp(n, "sortedDescending") ||
              !strcmp(n, "sortedArray") || !strcmp(n, "sortedArrayDescending"))) {
    int desc = strstr(n, "Descending") != NULL;
    Text compare =
        desc ? "(a:any,b:any)=>a<b?1:a>b?-1:0" : "(a:any,b:any)=>a<b?-1:a>b?1:0";
    if (strstr(n, "Array")) {
      return fmt(p, "%s.slice().sort(%s)", x, compare);
    }
    p->equality_used = 1;
    return fmt(p,
               "((xs:any,cmp:any)=>typeof "
               "xs.sortedWith==='function'?xs.sortedWith(cmp):$kList([...xs].sort(cmp))"
               ")(%s,%s)",
               x, compare);
  }
  return NULL;
}
