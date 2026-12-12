# resources/
String resources are managed by src/gae_resource.c: a static table keyed by
(string id, language id) with fallback to a default language. Add strings with
gae_res_add(id, lang, utf8). Used by the notification/menu tests.
