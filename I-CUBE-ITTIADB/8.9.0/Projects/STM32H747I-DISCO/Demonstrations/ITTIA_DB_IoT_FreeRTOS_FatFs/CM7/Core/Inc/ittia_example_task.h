/*
 * ittia_example_task.h
 */

#ifndef INC_ITTIA_EXAMPLE_TASK_H_
#define INC_ITTIA_EXAMPLE_TASK_H_

/* Include ITTIA DB header for table storage */
#include "ittia/db/db_iot_storage.h"

void IttiaExampleTask(void * pvParameters);

int run_ittia_example(db_t db_conn);


#endif /* INC_ITTIA_EXAMPLE_TASK_H_ */
