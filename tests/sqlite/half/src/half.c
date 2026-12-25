#include <sqlite3ext.h>
SQLITE_EXTENSION_INIT1

static void half(sqlite3_context* to, int n, sqlite3_value** of)
{
	(void)n;
	sqlite3_result_double(to, 0.5 * sqlite3_value_double(of[0]));
}

__attribute__((__visibility__("default"))) int sqlite3_half_init(sqlite3* db, char** error, const sqlite3_api_routines* api)
{
	SQLITE_EXTENSION_INIT2(api);
	(void)error;
	return sqlite3_create_function(db, "half", 1, SQLITE_UTF8, 0, half, 0, 0);
}
