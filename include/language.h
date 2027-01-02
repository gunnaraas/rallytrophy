// The languages of the game and the loading of their text table (language.cpp). GetText() is in rallytrophy.h.
#ifndef LANGUAGE_H
#define LANGUAGE_H

void LoadLanguageList(void);
int GetLanguageCount(void);
const char* GetLanguageName(int index);
const char* GetLanguageInitials(int index);
int GetLanguageId(int index);              // the PRIMARYLANGID
void LoadLanguageTexts(int language);
void FreeLanguageTexts(void);
int GetLanguage(void);                     // the index of the language loaded

#endif
