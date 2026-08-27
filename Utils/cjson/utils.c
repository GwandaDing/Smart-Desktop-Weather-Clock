#include "utils.h"
#include "string.h"
/**
 * @brief   查找字符串中某个字符第一次出现的位置
 *
 * @param   str 字符串
 * @param   ch 字符
 * @return  int 位置
 */
int char_at(char *str, char ch)
{
    int len = strlen(str);
    int i = 0;
    while (i++ < len)
    {
        if (str[i] == ch)
        {
            return i;
        }
    }
    return -1;
}
