#ifndef TEXT_HEADER
#define TEXT_HEADER
#define JAPANESE 0
#define ENGLISH 1
// messages: 32 (column, row) pairs of the font
enum { MSG_SALVANDO = 0, MSG_DUNGEON = 4, MSG_ITEM = 12, MSG_ACHOU = 53, MSG_DESC = 54 };
int drawText(int msg, int x, int y);
int drawCharacter(int cx, int cy, int x, int y);
void drawTextCentered(int msg, int x, int y);
int textLength(int msg);
void setLanguage(char lan);
char getLanguage();
#endif
