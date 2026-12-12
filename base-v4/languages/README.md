# languages/
Language registration is code, not data files: src/gae_lang.c keeps every
registered language (Arabic is added, never replaces one), with no-filesystem
persistence (gae_lang_save/load). Add a language with gae_lang_register(code,name,dir).
