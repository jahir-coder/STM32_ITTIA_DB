/**************************************************************************/
/*                                                                        */
/*      Copyright (c) 2005-2022 by ITTIA L.L.C. All rights reserved.      */
/*                                                                        */
/*  This software is copyrighted by and is the sole property of ITTIA     */
/*  L.L.C.  All rights, title, ownership, or other interests in the       */
/*  software remain the property of ITTIA L.L.C.  This software may only  */
/*  be used in accordance with the corresponding license agreement.  Any  */
/*  unauthorized use, duplication, transmission, distribution, or         */
/*  disclosure of this software is expressly forbidden.                   */
/*                                                                        */
/*  This Copyright notice may not be removed or modified without prior    */
/*  written consent of ITTIA L.L.C.                                       */
/*                                                                        */
/*  ITTIA L.L.C. reserves the right to modify this software without       */
/*  notice.                                                               */
/*                                                                        */
/*  info@ittia.com                                                        */
/*  http://www.ittia.com                                                  */
/*                                                                        */
/*                                                                        */
/**************************************************************************/

/** @file
 *
 * The ITTIA DB IoT Embedded C API.
 */

#ifndef DB_STREAM_H
#define DB_STREAM_H

#include <ittia/db/db_environment.h>
#include <ittia/db/db_coltype.h>

C_HEADER_BEGIN

/** @addtogroup CAPIStream
 *  @{ */ 

/**
 * @brief db_stream_environment_t is a handle to a namespace of registered IoT Streams.
 */
typedef struct db_stream_graph_s* db_stream_environment_t;

/**
 * @brief db_stream_graph_t is a handle to a graph of stream processing nodes.
 */
typedef struct db_stream_graph_s* db_stream_graph_t;

/**
 * @brief db_stream_node_t is a handle to a node in a stream processing graph.
 */
typedef struct db_stream_node_s* db_stream_node_t;

/**
 * @brief db_stream_callback_t describes the callback function for a @ db_stream_node_t.
 */
typedef void (*db_stream_callback_t)(db_stream_node_t, void *);

/**
 * Aggregate functions.
 */
enum db_aggregate_t {
    DB_AGGREGATE_GROUP_BY,
    DB_AGGREGATE_END_TIMESTAMP,
    DB_AGGREGATE_COUNT,
    DB_AGGREGATE_SUM,
    DB_AGGREGATE_AVERAGE,
};

/**
 * Aggregate field definition.
 */
typedef struct {
    db_fieldno_t source_fieldno;
    enum db_aggregate_t aggregate;
    const char * field_name;
} db_aggregate_field_t;

/**
 * @brief db_stream_create_graph allocates an empty stream processing graph
 * @param [out] graph
 *   Destination for the stream graph handle
 * @param mem
 *   Memory buffer in which to create the graph and its nodes
 * @param size
 *   Size of memory buffer in bytes
 * @returns
 *   DB_NOERROR on success, negative number on failure
 *
 *  Use this function to create a graph in @a mem of @a size bytes. The 
 *  stream graph is returned through a reference to @a graph.  
 */
dbstatus_t db_stream_create_graph(db_stream_graph_t * graph, void * mem, size_t size);

/**
 * @brief db_stream_free_graph frees a graph previously created.
 * @param graph
 *   Stream graph handle
 * @param [out] peak_memory_size
 *   Actual number of bytes used by the graph and its nodes
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 * Use this function to free the memory used by @a graph. The graph handle and
 * all associated nodes must not be used after this function is called.
 */
void db_stream_free_graph(db_stream_graph_t graph, size_t * peak_memory_size);

/**
 * @brief db_stream_create_row_input creates an input row into a streaming graph.
 * @param [out] output
 *   Destination node for row output
 * @param graph
 *   Graph in which to create the node and its dependents
 * @param field_list
 *   Schema to use for input row
 * @param field_count
 *   Number of fields in @a field_list
 * @param timestamp_field
 *   Index of field to use as the transaction timestamp
 * @param key_field
 *   Index of field to use as a key
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * This function requires a stream @a graph to be initialized previously to this call.
 *    Use this function to create an input node to a data stream, the created node will be
 *    returned through a reference to @a output.
 * 
 *   * The @a field_list contains the schema for an input row to the node.
 */
dbstatus_t db_stream_create_row_input(db_stream_node_t * output, db_stream_graph_t graph, const db_fielddef_t * field_list, const db_len_t field_count, db_fieldno_t timestamp_field, db_fieldno_t key_field);

/**
 * @brief db_stream_set_null sets a data stream field to null.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  Use this function to clear the current value for the @a field of the stream node @a stream. The field must have been defined with the DB_NULLABLE flag.
 */
dbstatus_t db_stream_set_null(db_stream_node_t stream, db_fieldno_t field);


/**
 * @brief db_stream_set_sint32 sets a signed 32 bit integer field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_sint32(db_stream_node_t stream, db_fieldno_t field, int32_t value);

/**
 * @brief db_stream_set_uint32 sets an unsigned 32 bit integer field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_uint32(db_stream_node_t stream, db_fieldno_t field, uint32_t value);

/**
 * @brief db_stream_set_uint64 sets a signed 64 bit integer field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_sint64(db_stream_node_t stream, db_fieldno_t field, int64_t value);

/**
 * @brief db_stream_set_uint64 sets an unsigned 64 bit integer field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_uint64(db_stream_node_t stream, db_fieldno_t field, uint64_t value);

/**
 * @brief db_stream_set_timestamp_usec sets the timestamp field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_timestamp_usec(db_stream_node_t stream, db_fieldno_t field, db_timestamp_usec_t value);

/**
 * @brief db_stream_set_float32 sets a 32 bit float field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_float32(db_stream_node_t stream, db_fieldno_t field, db_float32_t value);

/**
 * @brief db_stream_set_float64 sets a 64 bit float field of data stream.
 * @param [in] stream
 *   Stream node of field to be set
 * @param field
 *   Destination field to set
 * @param value
 *   Value of stream to set
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  *  Use this function to set the @a field of the stream node @a stream to the value of @a value.
 */
dbstatus_t db_stream_set_float64(db_stream_node_t stream, db_fieldno_t field, db_float64_t value);

/**
 * @brief db_stream_process processes the fields set currently in the stream.
 * @param [in] stream
 *   Stream to process
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * @returns
 *   DB_EINVAL if the node does not support processing input.
 * 
 *  * This function will process the current input(s) of the @a stream at the time of calling it. 
 */
dbstatus_t db_stream_process(db_stream_node_t stream);

/**
 * @brief db_stream_create_row_output creates an output row to a streaming graph.
 * @param [out] output
 *   Destination node for output row
 * @param input
 *   Destination graph to add row to 
 * @param callback
 *   (OPtional) Reference to a callback function 
 * @param argument
 *   (Optional) Argument to callback function
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a node to process output from the stream @a input using the callback
 *  function (optional) @a callback provided with the optional argument @a argument to the callback function. 
 *  
 *  * The output is returned via reference to the output node by @a output.
 *  
 */
dbstatus_t db_stream_create_row_output(db_stream_node_t * output, db_stream_node_t input, db_stream_callback_t callback, void * argument);

/**
 * @brief db_stream_get_tag gets the tag of an entry in a data stream.
 * @param stream
 *   Destination stream to get tag from
 * @returns
 *   '+' for a new entry in the stream
 *   '-' for a deletion in the stream
 *   'U' for an update in the stream
 * 
 *  * Use this function to get the tag from an entry in a data stream, 
 *    this function can be used inside a callback function to the streaming
 *   node @a stream.
 */
char db_stream_get_tag(db_stream_node_t stream);

/**
 * @brief db_stream_get_transaction_timestamp gets the timestamp value of the most recent transaction.
 * @param stream
 *   Destination node for output row
 * @returns
 *   Timestamp value of transaction
 * 
 *  Use this function to return the latest transaction made from a streaming node.
 */
int64_t db_stream_get_transaction_timestamp(db_stream_node_t stream);

/**
 * @brief db_stream_is_null checks if a field has a value
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from
 * @return true when field is null or invalid
 * @return false when field has a value
 */
bool db_stream_is_null(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_sint32 gets the value of the given field.
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   Signed 32 bit integer
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
int32_t db_stream_get_sint32(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_uint32 gets the value of the given field.
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   Unsigned 32 bit integer
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
uint32_t db_stream_get_uint32(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_sint64 gets the value of the given field.
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   Signed 64 bit integer
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
int64_t db_stream_get_sint64(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_uint64 gets the value of the given field.
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   Unsigned 64 bit integer
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
uint64_t db_stream_get_uint64(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_timestamp_usec gets the timestamp of the given field.
 * @param stream
 *   Target stream to get the timestamp from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   Timestamp in microsecond format (us)
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
db_timestamp_usec_t db_stream_get_timestamp_usec(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_float32 gets the value of the given field.
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   32 bit float
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
db_float32_t db_stream_get_float32(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_get_float64 gets the value of the given field.
 * @param stream
 *   Target stream to get the value from
 * @param field
 *   Field to get the target value from 
 * @returns
 *   64 bit float
 * 
 *  * This function returns the value from the output node @a stream at the given field @a field.
 */
db_float64_t db_stream_get_float64(db_stream_node_t stream, db_fieldno_t field);

/**
 * @brief db_stream_create_queue creates a buffer of stream results in a queue. 
 * @param [out] output
 *   Target node to queue results in
 * @param input
 *   Input node that inserts rows to the queue
 * @param queue_row_count
 *   Maximum number of entries to store in the queue 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 */
dbstatus_t db_stream_create_queue(db_stream_node_t * output, db_stream_node_t input, size_t queue_row_count);

/**
 * @brief db_stream_queue_next reads the next queued value into a node
 * @param [out] queue
 *   Queue node
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * @returns
 *   DB_ENOMOREDATA when the queue is empty
 */
dbstatus_t db_stream_queue_next(db_stream_node_t queue);

/**
 * @brief db_stream_create_filter_sint32 creates a filter on the input node.
 * @param [out] output
 *   Output node from filter
 * @param input
 *   Input node to supply row to filter on 
 * @param field
 *   Field of input row to apply filter to
 * @param compare_op
 *   Type of filter to apply 
 * @param value
 *   Value to use with filter 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a filter on a streaming node. The @a compare_op will be applied on the @a input
 *   node on the given @a field using the @a value.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_filter_sint32(db_stream_node_t * output, db_stream_node_t input, db_fieldno_t field, db_seek_t compare_op, int32_t value);

/**
 * @brief db_stream_create_filter_uint32 creates a filter on the input node.
 * @param [out] output
 *   Output node from filter
 * @param input
 *   Input node to supply row to filter on 
 * @param field
 *   Field of input row to apply filter to
 * @param compare_op
 *   Type of filter to apply 
 * @param value
 *   Value to use with filter 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a filter on a streaming node. The @a compare_op will be applied on the @a input
 *   node on the given @a field using the @a value.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_filter_uint32(db_stream_node_t * output, db_stream_node_t input, db_fieldno_t field, db_seek_t compare_op, uint32_t value);

/**
 * @brief db_stream_create_filter_sint64 creates a filter on the input node.
 * @param [out] output
 *   Output node from filter
 * @param input
 *   Input node to supply row to filter on 
 * @param field
 *   Field of input row to apply filter to
 * @param compare_op
 *   Type of filter to apply 
 * @param value
 *   Value to use with filter 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a filter on a streaming node. The @a compare_op will be applied on the @a input
 *   node on the given @a field using the @a value.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_filter_sint64(db_stream_node_t * output, db_stream_node_t input, db_fieldno_t field, db_seek_t compare_op, int64_t value);

/**
 * @brief db_stream_create_filter_uint64 creates a filter on the input node.
 * @param [out] output
 *   Output node from filter
 * @param input
 *   Input node to supply row to filter on 
 * @param field
 *   Field of input row to apply filter to
 * @param compare_op
 *   Type of filter to apply 
 * @param value
 *   Value to use with filter 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a filter on a streaming node. The @a compare_op will be applied on the @a input
 *   node on the given @a field using the @a value.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_filter_uint64(db_stream_node_t * output, db_stream_node_t input, db_fieldno_t field, db_seek_t compare_op, uint64_t value);

/**
 * @brief db_stream_create_filter_float32 creates a filter on the input node.
 * @param [out] output
 *   Output node from filter
 * @param input
 *   Input node to supply row to filter on 
 * @param field
 *   Field of input row to apply filter to
 * @param compare_op
 *   Type of filter to apply 
 * @param value
 *   Value to use with filter 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a filter on a streaming node. The @a compare_op will be applied on the @a input
 *   node on the given @a field using the @a value.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_filter_float32(db_stream_node_t * output, db_stream_node_t input, db_fieldno_t field, db_seek_t compare_op, float32_t value);

/**
 * @brief db_stream_create_filter_float64 creates a filter on the input node.
 * @param [out] output
 *   Output node from filter
 * @param input
 *   Input node to supply row to filter on 
 * @param field
 *   Field of input row to apply filter to
 * @param compare_op
 *   Type of filter to apply 
 * @param value
 *   Value to use with filter 
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a filter on a streaming node. The @a compare_op will be applied on the @a input
 *   node on the given @a field using the @a value.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_filter_float64(db_stream_node_t * output, db_stream_node_t input, db_fieldno_t field, db_seek_t compare_op, float64_t value);

/**
 * @brief db_stream_create_time_interval_window creates a range of timestamps called a window.
 * @param [out] output
 *   Output node with window applied
 * @param input
 *   Input node that supplies row to window 
 * @param window_size
 *   Size of the window, in microseconds (usec)
 * @param window_slide
 *   Window slide interval, in microseconds (usec)
 * @param buffer_row_count
 *   Size of the buffer to queue the window (number of entries)
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  * Use this function to create a time window on a streaming node. Input rows will be automatically removed from the output when they are older than @a window_size microseconds. 
 *   If @a window_slide is less than or equal to zero, each input row will be immediately emitted as output. Otherwise, the operator will only emit output every @a window_slide microseconds.
 *   The @a buffer_row_count specifies the maximum number of input rows to buffer per window.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_time_interval_window(db_stream_node_t * output, db_stream_node_t input, db_interval_t window_size, db_interval_t window_slide, int32_t buffer_row_count);

/**
 * @brief db_stream_create_aggregates creates a list of aggregates to apply. 
 * @param [out] output
 *   Output node with aggregate(s) applied
 * @param input
 *   Input node that supplies entries to the aggregates
 * @param field_list
 *   List of aggregate fields to output from this stream node. 
 * @param field_count
 *   Number of fields to aggregate.
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 *  This function creates a list of aggregates to be applied on the given @a field_list.
 * 
 *  The output node containing the applied filter is returned through reference to @a output. 
 */
dbstatus_t db_stream_create_aggregates(db_stream_node_t * output, db_stream_node_t input, const db_aggregate_field_t * field_list, size_t field_count);

/**
 * @brief db_stream_create_join_all_within joins a number of input nodes into one output.
 * @param [out] output
 *   Output node with join applied
 * @param input_list
 *   List of input nodes to join on
 * @param join_key_list
 *   List of keys to join inputs on
 * @param join_source_count
 *   Numer of inputs to join on
 * @param within_time_interval
 *   Window of time (in microseconds) to join on
 * @param buffer_row_count
 *   Size of the buffer to queue the join results (number of entries)
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 * This function joins the row entries from the stream nodes defined in @a
 * input_list according the keys defined in the @a join_source_count and within
 * the time interval defined by @a within_time_interval.
 */
dbstatus_t db_stream_create_join_all_within(db_stream_node_t * output, db_stream_node_t * input_list, db_fieldno_t * join_key_list, int32_t join_source_count, int64_t within_time_interval, int32_t buffer_row_count);
/** @} */


/// Open the database object, which must already exist.
#define DB_OPEN_EXISTING       0x000000u
/// Open the database object, creating it if necessary.
#define DB_OPEN_OR_CREATE      0x100000u
/// Create an empty database object, replacing an existing database if necessary.
#define DB_CREATE_OR_OVERWRITE 0x200000u
/// Create an empty database object, which must not already exist.
#define DB_CREATE_NEW          0x300000u

/// How to materialize streaming events
typedef enum {
    /// Refresh table from continuous query result: record insert, update,
    /// and delete events.
    DB_MATERIALIZE_REFRESH,
    /// Perform in-place updates to table without removal: record insert
    /// and update events, ignore delete events.
    DB_MATERIALIZE_IN_PLACE,
    /// Append full history of query results as table rows: append insert
    /// and update events, ignore delete events.
    DB_MATERIALIZE_APPEND,
    /// Output to time series columns: add row for insert events, put for
    /// update events, ignore delete events.
    DB_MATERIALIZE_TIME_SERIES,
} db_materialization_policy_t;

/// Configuration for #db_stream_create_table_output
typedef struct db_table_output_policy_t {
    /// How to materialize streaming events
    db_materialization_policy_t materialization_policy;

    /// Number of stream events to process per table insert or update.
    /// If the scale down factor is less than or equal to 1, all events are recorded to the table.
    /// Otherwise, events to skip are randomly selected.
    int32_t scale_down_factor;

    /// Maxmimum number of values to store in each time series column.
    /// This value is only used when policy is DB_MATERIALIZE_TIME_SERIES.
    int32_t time_series_size;
} db_table_output_policy_t;


/**
 * @brief db_stream_create_table_output creates a node to output stream events into a table.
 * @param [out] output
 *   Output node for table output
 * @param input
 *   Input node that supplies entries to the table
 * @param database
 *   Database connection
 * @param table_name
 *   Name of table to open or create
 * @param flags
 *   Flags which specify whether the table should be created or must already exist.
 * @param policy
 *   Table output policy defines how stream events are mapped to table rows.
 * @param buffer_row_count
 *   Maximum number of rows to update or refresh.
 * @returns
 *   DB_NOERROR on success.
 * @returns
 *   negative error code on failure.
 */
dbstatus_t db_stream_create_table_output(db_stream_node_t * output, db_stream_node_t input, db_t database, const char * table_name, uint32_t flags, db_table_output_policy_t * policy, int32_t buffer_row_count);


/**
 * @brief db_stream_create_graph allocates a namespace of registered IoT Streams
 * @param [out] stream_env
 *   Destination for environment handle
 * @returns
 *   DB_NOERROR on success, negative number on failure
 */
dbstatus_t db_stream_create_environment(db_stream_environment_t * stream_env);

/**
 * @brief db_stream_free_environment frees an environment previously created.
 * @param stream_env
 *   Stream environment handle
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 * Use this function to free the memory used by @a stream_env. All stream
 * graphs with output registered must be made free before the corresponding
 * environment(s).
 * 
 * The environment handle must not be used after this function is called.
 */
void db_stream_free_environment(db_stream_environment_t stream_env);


/**
 * @brief db_stream_register_output registers stream output as a real-time view
 * @param [out] node
 *   Destination node for further processing on the same graph
 * @param input
 *   Stream node to use as input to the real-time view
 * @param stream_env
 *   Stream environment handle in which to register the real-time view
 * @param stream_name
 *   Name of real-time view to register in the environment
 *
 * @returns
 *   DB_NOERROR on success, negative number on failure
 */
dbstatus_t db_stream_register_output(db_stream_node_t * node, db_stream_node_t input, db_stream_environment_t stream_env, const char * stream_name);

/** 
 * When reading input from a registered stream, process updates as inserts and
 * ignore deletes.
 * @see db_stream_create_queued_input
 */
#define DB_FOR_SYSTEM_TIME_ALL 1u

/**
 * @brief db_stream_create_row_input creates an input queue from a named stream into a streaming graph.
 * @param [out] node
 *   Destination for the created node
 * @param graph
 *   Graph in which to create the node and its dependents
 * @param stream_env
 *   Stream environment handle in which to find the real-time view
 * @param stream_name
 *   Name of real-time view to previously registered in the environment
 * @param flags
 *   Bitwise combination of:
 *   - #DB_FOR_SYSTEM_TIME_ALL: process updates as inserts and ignore deletes
 * @param queue_row_count
 *   Minimum number of rows for which to allocate a queue
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 * An input queue is added to the @a graph and filled from @a stream_name in
 * the @a stream_env environment. The queue is read into @a node when
 * #db_stream_process_queued_input is called.
 */
dbstatus_t db_stream_create_queued_input(db_stream_node_t * node, db_stream_graph_t graph, db_stream_environment_t stream_env, const char * stream_name, uint32_t flags, size_t queue_row_count);

/**
 * @brief db_stream_process_queued_input processes all queued input on a given graph
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * @returns
 *   DB_ESTATE if the graph contains no queues
 * 
 * db_stream_process_queued_input is thread-safe, provided graph nodes are
 * only created before it is first called.
 * 
 * db_stream_process_queued_input runs until all queued inputs have been processed and
 * #db_stream_finish_processing is called for the same @a graph.
 */
dbstatus_t db_stream_process_queued_input(db_stream_graph_t graph);

/**
 * @brief Configuration options for execution of a stream SQL statement.
 */
typedef struct db_stream_sql_config_s {
    /**
     * @brief Reserve enough memory to queue this number of rows per input
     * stream listed in the FROM and JOIN clauses.
     */
    size_t input_queue_row_count;
} db_stream_sql_config_t;

/**
 * @brief db_stream_create_sql creates a continuous query node from an SQL
 * CSELECT statement.
 * @param [out] node
 *   Destination for the created node
 * @param graph
 *   Graph in which to create the node and its dependents
 * @param stream_env
 *   Stream environment handle in which to find named streams
 * @param statement
 *   The CSELECT statement text to execute.
 * @param config
 *   Optional configuration options.
 * @returns
 *   DB_NOERROR on success, negative number on failure
 * 
 * An input queue is added to the @a graph for each stream named in the query.
 * The results of the SQL CSELECT query are output from @a node when
 * #db_stream_process_queued_input is called.
 */
dbstatus_t db_stream_create_sql(db_stream_node_t * node, db_stream_graph_t graph, db_stream_environment_t stream_env, const char * statement, const db_stream_sql_config_t * config);

/**
 * @brief db_stream_finish_processing stops processing once all queues are empty
 * 
 * db_stream_finish_processing is thread-safe.
 * 
 * This function affects the next call to #db_stream_process_queued_input for
 * the same @a graph in any thread, and can be used to stop a concurrent
 * #db_stream_process_queued_input that is already running in another thread.
 * 
 * All inputs queued before db_stream_finish_processing is called are guaranteed
 * to be processed in the next or a concurrent call to
 * #db_stream_process_queued_input.
 */
dbstatus_t db_stream_finish_processing(db_stream_graph_t graph);

C_HEADER_END

#endif // DB_STREAM_H
