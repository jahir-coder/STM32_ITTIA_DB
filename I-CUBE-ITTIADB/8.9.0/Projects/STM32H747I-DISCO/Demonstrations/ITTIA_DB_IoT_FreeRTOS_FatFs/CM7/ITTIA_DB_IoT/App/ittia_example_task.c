

#include "ittia_example_task.h"

#include "main.h"
#include "dbs_error_info.h"

#include <stdio.h>


#define kPageSize               (4 * 1024)
#define kCacheSize              (80 * 1024)


void IttiaExampleTask(void * pvParameters)
{
  static uint64_t page_cache[kCacheSize / sizeof(uint64_t )];

  printf("\nITTIA DB IoT Example\n");
  printf("====================\n\n");

  printf("Using %d KiB page cache with %d byte page size\n",
        (int)kCacheSize/1024,
        (int)kPageSize);

  static const uint32_t file_mode = DB_CREATE_OR_OVERWRITE;

  const char * dbfile = "example.db";

  printf("Create IoT file storage:\n");
  /*
   * Create an IoT database file in which to capture calculation results.
   * Other tasks will read from the time series entities created here.
   */
  dbstatus_t Status;
  Status = db_open_iot_file_storage(dbfile, NULL, file_mode, kPageSize, page_cache, sizeof page_cache, NULL);

  if (DB_SUCCESS(Status)) {
    db_t db;
    Status = db_connect(&db, dbfile, NULL, NULL, NULL);

    if (DB_SUCCESS(Status)) {
      run_ittia_example(db);

      printf("Closing database storage\n");

      // Release database handle and finalize transactions
      db_disconnect(db);
    }
    db_close_storage(dbfile);
  }

  if (DB_FAILED(Status)) {
	printf("Database initialization error: %s\n", dbs_get_error_info(Status).description);
  }

  if (DB_FAILED(db_done_ex(NULL))) {
    printf("Failed in db_done_ex\n");
  }
  else {
	  printf("End of example\n");
  }
}
