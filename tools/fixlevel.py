#!/usr/bin/env python3
"""Normalises a Level-Editor export so it compiles as its own translation unit:
 - replaces the duplicated typedef block by  #include "LevelFormat.h"
 - fixes the editor's  .songId  ->  .audioId  (the struct field is called audioId)
Safe to run several times."""
import re, sys
for p in sys.argv[1:]:
    s = open(p, encoding='utf-8').read()
    s = re.sub(r'#include "AudioDatabase\.h"\s*#include <stdint\.h>\s*typedef struct \{.*?\} LevelObject;\s*typedef struct \{.*?\} LevelData;',
               '#include "LevelFormat.h"', s, flags=re.S)
    s = s.replace('.songId', '.audioId')
    open(p, 'w', encoding='utf-8').write(s)
    print('fixed', p)
