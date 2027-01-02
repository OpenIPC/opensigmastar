#include <linux/string.h>
#include "ge_ut.h"

int _GeUtSplit(char **arr, char *str, char *del)
{
    char *cur = str;
    char *token;
    int cnt = 0;

    token = strsep(&cur, del);
    while (token)
    {
        arr[cnt] = token;
        cnt++;
        token = strsep(&cur, del);
    }
    return cnt;
}

void GeUtParsingCommand(char *str, GeUtStrConfig_t *pstStrCfg)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = _GeUtSplit(pstStrCfg->argv, str, del);
    len = strlen(pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}
