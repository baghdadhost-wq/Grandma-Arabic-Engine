/* The 14 sentences required by the v4 spec (section 13) + extra cases. UTF-8. */
#ifndef GAE_TEST_SENTENCES_H
#define GAE_TEST_SENTENCES_H
static const char *const SENT[] = {
    "مرحبا بكم في عالم الجدة",
    "جامعة النهرين – كلية هندسة المعلومات",
    "الأستاذ مصطفى علي عبدالكريم",
    "موعد المحاضرة الساعة 10:30 صباحا",
    "لديك 15 رسالة جديدة من WhatsApp",
    "Bluetooth متصل بنسبة 85%",
    "Hello مصطفى كيف حالك اليوم؟",
    "التاريخ 2026/12/12 والوقت 07:30 AM",
    "السلام عليكم ورحمة الله وبركاته",
    "وزارة التعليم العالي والبحث العلمي",
    "النتيجة (ناجح) اليوم",
    "السعر 12.50 دولار",
    "خصم 85% حتى نهاية الأسبوع",
    "المادة (40) من القانون رقم (23) لسنة 2008",
};
#define NSENT (sizeof SENT / sizeof SENT[0])
static const char *const EXTRA[] = {
    "بِسْمِ اللَّهِ الرَّحْمَٰنِ الرَّحِيمِ",          /* harakat, shadda, dagger alef */
    "كتابٌ جميلٌ وقلمًا جديدًا ومدرسةٍ",               /* tanween */
    "قال «المدير [في الاجتماع (الأول)]» نعم",           /* nested brackets */
    "رسالة جديدة 😀👍 من أحمد",                         /* emoji (no glyph -> box) */
    "لا إله إلا الله",                                  /* lam-alef ligatures */
    "ب\xE2\x80\x8C" "ب ب\xE2\x80\x8D",                  /* ZWNJ, ZWJ */
    "Line one\nالسطر الثاني\nThird line",               /* paragraphs */
};
#define NEXTRA (sizeof EXTRA / sizeof EXTRA[0])
#endif
