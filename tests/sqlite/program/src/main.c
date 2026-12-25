/* A plugin system that knows nothing of openkal works as it is: SQLite opens an extension written as its
 * documentation shows one (design 2026-12-25, V10 and M80). */
#include <sqlite3.h>
#include <stdio.h>
#include <string.h>

static int g_failures;

static void check(int held, const char* what, const char* said)
{
	printf("  %s %s%s%s\n", held ? "ok  " : "FAIL", what, held || !said ? "" : ": ", held || !said ? "" : said);
	fflush(stdout);
	if (!held) ++g_failures;
}

static int first(void* out, int n, char** row, char** names)
{
	(void)names;
	if (n) snprintf(out, 32, "%s", row[0]);
	return 0;
}

int main(void)
{
	sqlite3* db = 0;
	char *said = 0, answer[32] = "";
	check(sqlite3_open(":memory:", &db) == SQLITE_OK, "a database is opened", 0);
	sqlite3_enable_load_extension(db, 1);
	check(sqlite3_load_extension(db, "./libhalf.okso", 0, &said) == SQLITE_OK, "sqlite3_load_extension opens an image", said);
	check(sqlite3_exec(db, "select half(7)", first, answer, &said) == SQLITE_OK && !strcmp(answer, "3.5"), "and what it defines is called", said);
	check(sqlite3_close(db) == SQLITE_OK, "the database is closed, and the image with it", 0);
	printf("-- failures: %d --\n", g_failures);
	return g_failures != 0;
}
