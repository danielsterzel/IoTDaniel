#ifndef TIME_MGR_H
#define TIME_MGR_H
#include <stdbool.h>
#include <time.h>

void time_mgr_init(void);
bool time_mgr_is_valid(void);
time_t time_mgr_now(void);
void time_mgr_get_local(struct tm *out);

#endif
