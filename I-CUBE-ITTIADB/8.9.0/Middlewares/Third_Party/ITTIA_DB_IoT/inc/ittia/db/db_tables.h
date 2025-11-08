/**************************************************************************/
/*                                                                        */
/*      Copyright (c) 2005-2023 by ITTIA L.L.C. All rights reserved.      */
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
/*  https://www.ittia.com                                                 */
/*                                                                        */
/*                                                                        */
/**************************************************************************/

/** @file
 *
 * The ITTIA DB Tables C API.
 */

#ifndef ITTIA_DB_TABLES_H
#define ITTIA_DB_TABLES_H

#include <ittia/os/os_config.h>
#include <ittia/os/os_byte_order.h>
#include <ittia/os/os_cpu.h>
#include <ittia/os/os_wait_time.h>
#include <ittia/db/db_defs.h>
#include <ittia/db/db_error.h>
#include <ittia/db/db_environment.h>
#include <ittia/db/db_coltype.h>

C_HEADER_BEGIN

/* types */
/** Row handle. @see CAPIRow @ingroup CAPIRow */
DB_DECLARE_HANDLE(db_row_t);
/** Cursor handle. @see CAPICursor @ingroup CAPICursor */
DB_DECLARE_HANDLE(db_cursor_t);
/** Sequence handle. @see CAPISequence @ingroup CAPISequence */
DB_DECLARE_HANDLE(db_sequence_t);
/** Variable type. @see CAPIDataTypes @ingroup CAPIDataTypes */
DB_DECLARE_HANDLE(db_vartype_t);

#ifdef __cplusplus
#define DB_RESULT_CONST(value) reinterpret_cast<db_result_t>(value)
#define DB_LEN_CONST(value) static_cast<db_len_t>(value)
#define DB_VARTYPE_CONST(value) reinterpret_cast<db_vartype_t>(value)
#else
#define DB_RESULT_CONST(value) (db_result_t)(value)
#define DB_LEN_CONST(value) (db_len_t)(value)
#define DB_VARTYPE_CONST(value) (db_vartype_t)(value)
#endif

/** Heap pointer type. Reserved for future use: always use NULL for arguments
 * of this type. */
typedef struct db_heap_s * db_heap_t;

#define DB_NAME(x) x
/** Type for characters in name strings. Applicable to table, field,
 * index, and sequence names
 */
typedef char  db_objname_t;

/** Wait time type. A value of #DB_WTIME_FAIL indicates an error. @see db_set_timeout, db_get_timeout, DB_WTIME_FAIL */
typedef os_wait_time_t db_wtime_t;
/** Variable address data type. @see db_bind_t::data_ptr, db_bind_t::data_ind */
typedef intptr_t       db_addr_t;

/**
 * Standard allocator for API data structures. This is declared at the
 * beginning of API data structures to manage memory allocation. Always
 * initialize this with #DB_ALLOC_INITIALIZER.
 *
 * @ingroup CAPISchemaTable
 *
 * @see db_oid_t, db_indexdef_t, db_tabledef_t
 */
typedef struct db_alloc_t
{
    db_heap_t  heap;
    uint16_t   mask;
} db_alloc_t;

/** Initialize the db_alloc member in API data structures. @see db_alloc_t */
#define DB_ALLOC_INITIALIZER() { NULL, 0 }

/** @addtogroup Errors
 *  @{ */

/** API call result. @see DB_OK, DB_FAIL, Errors */
typedef struct rc_s *         db_result_t;

/** A result of success. No error code was set. @see Errors */
#define DB_OK                 DB_RESULT_CONST(1)

/** A result of failure for functions that return #db_result_t. An error code was set.
 * @see get_db_error, Errors. */
#define DB_FAIL               DB_RESULT_CONST(0)
/** A result of failure for functions that return #db_wtime_t. An error code was set.
 * @see get_db_error, Errors. */
#define DB_WTIME_FAIL         (DB_WAIT_FOREVER - 1)
/** A result of failure for functions that return #db_len_t. An error code was set.
 * @see get_db_error, Errors. */
#define DB_LEN_FAIL           DB_LEN_CONST(-0x100)


#define DB_WAIT_FOREVER     OS_WAIT_FOREVER
/** @} */

typedef enum
{
    DB_SEEK_BEFORE_FIRST, /**< Position cursor before the first row. */
    DB_SEEK_FIRST,        /**< Position cursor at the first row. */
    DB_SEEK_NEXT,         /**< Advance cursor to the next row. */
    DB_SEEK_PRIOR,        /**< Advance cursor to the previous row. */
    DB_SEEK_LAST,         /**< Position cursor at the last row. */
    DB_SEEK_AFTER_LAST,   /**< Position cursor after the last row. */

    DB_SEEK_RELATIVE,     /**< Position cursor at an absolute offset. */
    DB_SEEK_ABSOLUTE      /**< Position cursor at an offset relative to its current position. */
} db_seek_position_t;

#define DB_IS_BEFORE_FIRST  (1)
#define DB_IS_AFTER_LAST    (2)

/** @name Data Types
 *  @{ */
/** @ingroup CAPIDataTypes */
typedef void *      db_object_t;  /**< Bound object data type. */
/** @} Data Types */

/**
 * BLOB access data type. A field is bound to this data structure to obtain
 * access to the data in a BLOB field. Set #offset and #chunk_size to select
 * the portion of the blob that should be read or written by #db_fetch or
 * #db_update_flags. The data will be read from or written to the memory
 * addressed by chunk_data.
 *
 * @ingroup CAPIDataTypes
 */
typedef struct db_blob_t
{
    db_len_t    blob_size;   /**< Actual BLOB size, filled at read.
                             * Set blob_size to truncate or expand BLOB during
                             * write operation. */
    db_len_t    offset;      /**< Offset of data to read or write. */
    db_len_t    chunk_size;  /**< Size of chunk to read or write. */
    db_len_t    actual_size; /**< Size of fetched chunk. */
    void *      chunk_data;  /**< Contents of field to read or update. */
} db_blob_t;

/* initialize the member */
/** @returns The size of the variable named @p member in a struct of given @p type.
 * @see db_bind_t::data_size */
#define DB_BIND_SIZE(type,member)   sizeof(((type*)DB_STATIC_CAST_ADDRESS)->member)

/** @returns The address offset of the variable named @p member in a struct of
 * given @p type.
 * @see db_bind_t::data_ptr, db_bind_t::data_ind */
#define DB_BIND_OFFSET(type,member) (((db_addr_t)&(((type*)DB_STATIC_CAST_ADDRESS)->member))-DB_STATIC_CAST_ADDRESS)

/** @returns The pointer given as @p var cast as a binding address.
 * @see db_bind_t::data_ptr */
#define DB_BIND_ADDRESS(var)        ((db_addr_t)(void*)(var))

/** Row binding description
 * @ingroup CAPIRow
 *
 * @see db_alloc_row, db_bind_field, db_qseek, db_qfetch, db_qinsert,
 * dbqupdate, db_bind_init, db_bind_destroy
 */
typedef struct db_bind_t
{
    db_fieldno_t   field_no;
    db_vartype_t   data_type;
    db_addr_t      data_ptr;
    db_len_t       data_size;
    db_addr_t      data_ind;

    uint32_t       data_flags;
} db_bind_t;

/** @addtogroup CAPITransaction
 *  @{ */

/**
 * @brief Begin a transaction.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param flags
 *   A #db_flags_t value comprising the bitwise combination of an isolation
 *   level flag and a lock mode flag.
 *   - Isolation level:
 *     - #DB_DEFAULT_ISOLATION
 *       Use the isolation level returned by #db_get_tx_default.
 *     - #DB_READ_COMMITTED
 *       Hide uncommitted changes from other concurrent connections.
 *     - #DB_REPEATABLE_READ
 *       Hide changes to rows previously read during the same transaction and
 *       all uncommitted changes.
 *     - #DB_SERIALIZABLE
 *       Hide changes to any range of rows previously accessed during the same
 *       transaction and all uncommitted changes.
 *   - Lock modes:
 *     - #DB_LOCK_DEFAULT
 *       Use #DB_LOCK_SHARED by default.
 *     - #DB_LOCK_SHARED
 *       Share access to the database with other transactions. This function
 *       will wait for transactions with an exclusive lock to finish.
 *     - #DB_LOCK_EXCLUSIVE
 *       Obtain exclusive access to the database for the duration of this
 *       transaction. This function will wait for all other transactions
 *       to finish.
 * 
 * @pre <code>0 == #db_is_active_tx(@a hdb)</code>
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_begin_tx function activates a transaction for the database connection
 * @p hdb. Each connection can have one active transaction at a time.
 * 
 * The active transaction must be completed with #db_commit_tx, #db_abort_tx, or
 * #db_disconnect.
 * 
 * All data access operations must occur inside a transaction. A transaction is
 * a logical group of operations that must all succeed or fail together. Changes
 * made to the database do not become permanent until the active transaction is
 * committed. A transaction can also be aborted, which will undo any changes
 * made since the transaction was started.
 * 
 * While a transaction is active, the connection is also isolated from changes
 * made by other connections. The isolation level and lock mode flags specify
 * how the database connection will interact with other concurrent connections.
 * 
 * To start a transaction explicitly, call the #db_begin_tx function:
 * 
 * @code
 * db_result_t rc;
 * rc = db_begin_tx(hdb, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT);
 * if (DB_OK == rc) {
 *     // Read and/or modify table data, then commit or abort the transaction
 *     // ...
 * }
 * @endcode
 * 
 * Even if a transaction is not explicitly started, #db_insert,
 * #db_update_flags, and #db_delete will each implicitly start a transaction 
 * with default flags if a transaction is not already active.
 * 
 * Transaction boundaries do not apply to time series data. Each operation on
 * a time series column or entity is atomic, immediately available to all
 * connections, and #DB_LAZY_COMPLETION.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL     Invalid @p hdb database handle, invalid @p flags parameter.
 * - #DB_ETXACTIVE
 *   A transaction is already running. Call #db_commit_tx or #db_abort_tx to
 *   finish the previous transaction before starting a new transaction. To
 *   continue using the previous transaction, ignore this error.
 * - #DB_ERANGE     Requested isolation level or lock mode is not supported.
 *
 * @see db_commit_tx, db_abort_tx, db_flush_tx, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_begin_tx(db_t hdb, db_flags_t flags);

/**
 * @brief Commit the active transaction of a database connection.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param flags
 *   A #db_flags_t value that specifies a transaction completion mode. One of:
 *  - #DB_DEFAULT_COMPLETION
 *    Use the completion mode returned by #db_get_tx_default.
 *  - #DB_LAZY_COMPLETION
 *    Delay write operations until many transactions are committed or the next
 *    call to #db_flush_tx.
 *  - #DB_GROUP_COMPLETION
 *    Share write operations with other concurrent transactions.
 *  - #DB_FORCED_COMPLETION
 *    Write changes immediately for this and all previously committed
 *    transactions.
 * 
 * @pre <code>1 == #db_is_active_tx(@a hdb)</code>
 * @post <code>0 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_commit_tx function commits the active transaction for the database
 * connection @p hdb.
 * 
 * The completion parameter controls when the changes made during the
 * transaction will be flushed from the database cache to permanent storage.
 * Once committed, changes cannot be voluntarily rolled back.
 * 
 * To commit the active transaction, call #db_commit_tx:
 * 
 * @code
 * db_result_t rc;
 * rc = db_begin_tx(hdb, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT);
 * if (DB_OK == rc) {
 *     // Read and/or modify table data (changes will be saved)
 *     // ...
 *     rc = db_commit_tx(hdb, DB_DEFAULT_COMPLETION);
 * }
 * @endcode
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL  Invalid @p hdb database handle, invalid flags parameter.
 * - #DB_ENOTX   No active transaction on connection @p hdb.
 * 
 * @see db_begin_tx, db_abort_tx, db_flush_tx, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_commit_tx(db_t hdb, db_flags_t flags);

/**
 * @brief Abort the active transaction of a database connection.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param flags
 *   A #db_flags_t value that specifies a transaction completion mode. One of:
 *  - #DB_DEFAULT_COMPLETION
 *    Use the completion mode previously set by #db_set_tx_default, or
 *    #DB_GROUP_COMPLETION by default.
 *  - #DB_LAZY_COMPLETION
 *    Delay write operations at the database's discretion or at the next call to
 *    #db_flush_tx.
 *  - #DB_GROUP_COMPLETION
 *    Share write operations with other concurrent transactions.
 *  - #DB_FORCED_COMPLETION
 *    Write changes immediately for all previously committed transactions.
 * 
 * @pre <code>1 == #db_is_active_tx(@a hdb)</code>
 * @post <code>0 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_abort_tx function rolls back changes made during the active
 * transaction for the database connection @p hdb.
 * 
 * To cancel the changes made during the transaction, call #db_abort_tx:
 * 
 * @code
 * db_result_t rc;
 * rc = db_begin_tx(hdb, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT);
 * if (DB_OK == rc) {
 *     // Read and/or modify table data (changes will be rolled back)
 *     // ...
 *     rc = db_abort_tx(hdb, DB_FORCED_COMPLETION);
 * }
 * @endcode
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL  Invalid @p hdb database handle, invalid @p flags parameter.
 * - #DB_ENOTX   No active transaction on connection @p hdb.
 */
DBDLL_API db_result_t        db_abort_tx(db_t hdb, db_flags_t flags);

/**
 * @brief Flush completed transactions to physical storage.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param flags
 *  - #DB_FLUSH_JOURNAL
 *    Flush only the journal.
 *  - #DB_FLUSH_STORAGE
 *    Flush storage and the journal.
 * 
 * @par Description
 * @parblock
 * The #db_flush_tx function forces all committed transactions to be written out
 * to physical storage media. All transactions for the database associated with
 * @c hdb are written, regardless of which connection performed the transaction.
 * 
 * Call #db_flush_tx to write transactions that were previously committed with
 * the #DB_LAZY_COMPLETION flag and not yet written at the database's
 * discretion.
 * 
 * #db_flush_tx has no effect when called after transactions committed with the
 * #DB_FORCED_COMPLETION or #DB_GROUP_COMPLETION flag.
 *
 * The #DB_FLUSH_JOURNAL flag will perform the minimum number of writes
 * necessary to preserve committed transactions. The #DB_FLUSH_STORAGE flag
 * writes all modified buffers, which may improve performance of automatic
 * recovery at the cost of reduced throughput. Both flags are equally reliable.
 * 
 * To write changes after a series of #DB_LAZY_COMPLETION transactions, call
 * #db_flush_tx:
 * 
 * @code
 * db_result_t rc;
 * rc = db_begin_tx(hdb, DB_DEFAULT_ISOLATION | DB_LOCK_DEFAULT);
 * if (DB_OK == rc) {
 *     // Read and/or modify table data (changes will be written later)
 *     // ...
 *     rc = db_commit_tx(hdb, DB_LAZY_COMPLETION);
 * }
 * // Perform database transactions
 * // ...
 * // Write any accumulated changes
 * rc = db_flush_tx(hdb, DB_FORCED_COMPLETION);
 * @endcode
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL  Invalid @p hdb database handle, invalid @p flags parameter.
 *
 * @see db_begin_tx, db_commit_tx, db_flush_tx, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_flush_tx(db_t hdb, db_flags_t flags);

/**
 * @brief Check if the database connection has an active transaction.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * 
 * @par Description
 * @parblock
 * The #db_is_active_tx function checks if the connection @c hdb has an active
 * transaction.
 * 
 * A transaction is active after any successful call to #db_begin_tx,
 * #db_insert, #db_update_flags, or #db_delete. No transaction is active after a
 * successful call to #db_commit_tx or #db_abort_tx.
 * @endparblock
 *
 * @return
 * - @c 1 (@c true) if a transaction is active for connection @c hdb.
 * - @c 0 (@c false) if no transaction is active for connection @c hdb.
 * @return
 * On failure, returns @c -1 and sets one of the following error codes:
 * - #DB_EINVAL  Invalid @p hdb database handle.
 * 
 * @see db_begin_tx, db_commit_tx, db_flush_tx, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API int                db_is_active_tx(db_t hdb);

/**
 * @brief Set default transaction mode for a database.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param flags
 *   A #db_flags_t value comprising the bitwise combination of an isolation
 *   level flag and a completion mode flag.
 *   - Isolation mode:
 *     - #DB_DEFAULT_ISOLATION
 *     - #DB_READ_COMMITTED
 *     - #DB_REPEATABLE_READ
 *     - #DB_SERIALIZABLE
 *   - Completion mode:
 *     - #DB_DEFAULT_COMPLETION
 *     - #DB_LAZY_COMPLETION
 *     - #DB_GROUP_COMPLETION
 *     - #DB_FORCED_COMPLETION
 * 
 * @par Description
 * @parblock
 * The #db_set_tx_default function can set the default isolation level and
 * completion mode for all future transactions across all connections to the
 * database accessed through @p hdb.
 * 
 * @code
 * db_result_t rc;
 * rc = db_set_tx_default(hdb, DB_READ_COMMITTED | DB_LAZY_COMPLETION);
 * @endcode
 * 
 * The #DB_DEFAULT_ISOLATION flag keeps the current default isolation level.
 * The #DB_DEFAULT_COMPLETION flag keeps the current default completion mode.
 * 
 * Defaults are reset to the database library's hard-coded defaults when the
 * database is closed with #db_close_storage.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL  Invalid @p hdb database handle, invalid @p flags parameter.
 * 
 * @see db_begin_tx, db_commit_tx, db_abort_tx, db_flush_tx, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_set_tx_default(db_t hdb, db_flags_t flags);

/**
 * @brief Get the default transaction mode for a database.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * 
 * @par Description
 * @parblock
 * The #db_get_tx_default function returns the default transaction isolation
 * level and completion mode for the database accessed through @p hdb.
 * 
 * @code
 * db_flags_t default_isolation_level = db_get_tx_default(hdb) & DB_ISOLATION_MASK;
 * db_flags_t default_completion_mode = db_get_tx_default(hdb) & DB_COMPLETION_MASK;
 * @endcode
 * 
 * To change the current defaults, call #db_set_tx_default. If
 * #db_set_tx_default has never been called since the database was opened,
 * the database library's hard-coded defaults are returned.
 * @endparblock
 *
 * @return
 * A #db_flags_t value that is the bitwise combination of a transaction
 * isolation flag and a transaction completion mode.
 * - Isolation mode:
 *   - #DB_READ_COMMITTED
 *   - #DB_REPEATABLE_READ
 *   - #DB_SERIALIZABLE
 * - Completion mode:
 *   - #DB_LAZY_COMPLETION
 *   - #DB_GROUP_COMPLETION
 *   - #DB_FORCED_COMPLETION
 * @return
 * On failure, returns @c -1 and sets one of the following error codes:
 * - #DB_EINVAL  Invalid @p hdb database handle.
 */
DBDLL_API db_flags_t         db_get_tx_default(db_t hdb);

/** @} */

/** @addtogroup CAPISchemaSequence
 *  @{ */

/** Sequence value data type. @see db_next_sequence */
typedef db_largeint_t      db_seqvalue_t;
#ifndef _DB_OMIT_SEQUENCE_NAMES
#define DB_SEQUENCE_MIN   INT64_MIN
#define DB_SEQUENCE_MAX   INT64_MAX
#endif

/** Sequence definition.
 * @see db_seqdef_init, db_seqdef_destroy, db_create_sequence */
typedef struct db_seqdef_t
{
    /** Sequence name */
    db_objname_t    seq_name[ DB_MAX_SEQUENCE_NAME + 1 ];
    /** Initial sequence value */
    db_seqvalue_t   seq_start;

    /** Reserved for future use */
    db_flags_t      seq_flags;
    /** Reserved for future use */
    db_seqvalue_t   seq_cache_size;
    /** Reserved for future use */
    db_seqvalue_t   seq_min;
    /** Reserved for future use */
    db_seqvalue_t   seq_max;
} db_seqdef_t;

/* seqdef helpers */
DBDLL_API db_result_t        db_seqdef_init(db_seqdef_t*);
DBDLL_API db_result_t        db_seqdef_destroy(db_seqdef_t*);

/* sequence handling */
DBDLL_API db_result_t        db_create_sequence(db_t,
                                                const db_objname_t *,
                                                const db_seqdef_t *);

DBDLL_API db_result_t        db_drop_sequence(db_t, const db_objname_t *);
DBDLL_API db_result_t        db_describe_sequence(db_t,
                                           const db_objname_t * name,
                                           db_seqdef_t *);

/** @} */

/* Tables and Indexes */

/** @addtogroup CAPISchemaIndex
 *  @{ */

/** Index field definition.
 * @see db_indexdef_t::fields, db_indexfield_init, db_indexfield_destroy */
typedef struct db_indexfield_t
{
    /** Number of the table field to include in the index. */
    db_fieldno_t   fieldno;
    /** Field flags: reserved for future use */
    db_flags_t     field_flags;
} db_indexfield_t;

DBDLL_API db_result_t        db_indexfield_init(db_indexfield_t*);
DBDLL_API db_result_t        db_indexfield_destroy(db_indexfield_t*);

#ifndef _DB_OMIT_INDEXTYPE_NAMES
/** Index Types */
typedef enum
{
    /** Default index type. */
    DB_INDEXTYPE_DEFAULT,
    /** B+tree index type. */
    DB_INDEXTYPE_BTREE
} db_indextype_t;
#endif

/** Index definition. 
 * @see db_create_index, db_describe_index, db_tabledef_t::indexes,
 * db_indexdef_init, db_indexdef_destroy, db_indexdef_set_indextype,
 * db_indexdef_set_field
 */
typedef struct db_indexdef_t
{
    db_alloc_t        db_alloc;

/** @cond INTERNAL */
#define _DBIDF_MANAGED_FIELDS 0x00001 /* fields are allocated from heap */
#define _DBIDF_INVALID        0x10000 /* object is in invalid state */
/** @endcond */

    /** Type of index. @see DB_INDEXTYPE_DEFAULT. */
    db_indextype_t    index_type;
    /** Name of index. */
    db_objname_t      index_name[DB_MAX_INDEX_NAME + 1];
    /**
     * Index mode.
     * One of:
     * - #DB_MULTISET_INDEX
     * - #DB_UNIQUE_INDEX
     * - #DB_PRIMARY_INDEX
     *
     * Combined with any of:
     * - #DB_CLUSTERING_INDEX
     */
    db_flags_t        index_mode;
    db_fieldno_t      nfields; /**< Number of indexed fields. */
    db_indexfield_t * fields;  /**< Array of indexes fields. */
} db_indexdef_t;

DBDLL_API db_result_t        db_indexdef_init(db_indexdef_t*,
                                       db_heap_t heap);
DBDLL_API db_result_t        db_indexdef_destroy(db_indexdef_t*);

DBDLL_API db_result_t        db_indexdef_set_indextype(db_indexdef_t*,
                                                db_indextype_t);

/* manage set of index fields, subject to be extended */
DBDLL_API db_result_t        db_indexdef_set_field_count( db_indexdef_t*,
                                                  db_fieldno_t);
DBDLL_API db_result_t        db_indexdef_set_field( db_indexdef_t*,
                                            db_fieldno_t nfield,
                                            const db_indexfield_t* field);

#ifndef _DB_OMIT_TABLETYPE_NAMES
/**
 * Table Types
 * @ingroup CAPISchemaTable
 */
typedef enum
{
    /** Default table type. */
    DB_TABLETYPE_DEFAULT   = 0,
    /** Key heap table type, stored on disk. */
    DB_TABLETYPE_KHEAP     = 1,
    /** Memory table, stored on in-memory storage. */
    DB_TABLETYPE_MEMORY    = 2,
    /** Clustered table, stored on disk and grouped by a clustering index. */
    DB_TABLETYPE_CLUSTERED = 3,
    /** Snapshot isolation table, stored on disk and grouped by a clustering index. */
    DB_TABLETYPE_SNAPSHOT  = 4,
    /** Circular sequential table. */
    DB_TABLETYPE_CIRCULAR  = 5,
    /** Record table. */
    DB_TABLETYPE_RECORD    = 6,
} db_tabletype_t;
#endif

/** @} */

/** @addtogroup CAPISchemaConstraint
 *  @{ */ 

/** The action cannot be performed on a referenced row. */
#define DB_FK_ACTION_RESTRICT       0
/** When the action is performed on key fields in a referenced row, the same
 * action is performed on referencing rows. */
#define DB_FK_ACTION_CASCADE        1
/** When the action is performed on key fields in a referenced row, all foreign
 * key fields in referencing rows are set to null. */
#define DB_FK_ACTION_SETNULL        2
/** When the action is performed on key fields in a referenced row, all foreign
 * key fields in referencing rows are set to their default values. */
#define DB_FK_ACTION_SETDEFAULT     3

/** Some fields in the foreign key may be null, in which case no row is
 * referenced. A row is only referenced when no foreign key fields are null. */
#define DB_FK_MATCH_SIMPLE          0
/** All fields in the foreign key must be null if any are null. A row is only
 * referenced when no foreign key fields are null. */
#define DB_FK_MATCH_FULL            1

/** The foreign key cannot be deferred until commit. */
#define DB_FK_NOT_DEFERRABLE        0
/** The foreign key can be deferred until commit. This feature is not
 * implemented. */
#define DB_FK_DEFERRABLE            1

/** The foreign key is initially immediate. */
#define DB_FK_CHECK_IMMEDIATE       0
/** The foreign key is initially deferred. This feature is not implemented. */
#define DB_FK_CHECK_DEFERRED        1

/**
 * Foreign key definition.
 */
typedef struct db_foreign_key_def_s
{
    /** Name of the foreign key constraint. Must be unique for each table. */
    db_objname_t    fk_name  [ DB_INDEX_NAME_SIZE ];
    /** Name of the table referenced by the foreign key. */
    db_objname_t    ref_table[ DB_TABLE_NAME_SIZE ];

    /** How to match multiple fields. @see DB_FK_MATCH_SIMPLE, DB_FK_MATCH_FULL */
    int8_t          match_option;
    /** Action to apply when a referenced key is updated.  @see
     * DB_FK_ACTION_RESTRICT, DB_FK_ACTION_CASCADE, DB_FK_ACTION_SETNULL,
     * DB_FK_ACTION_SETDEFAULT
     */
    int8_t          update_rule;
    /** Action to apply when a referenced row is deleted.  @see
     * DB_FK_ACTION_RESTRICT, DB_FK_ACTION_CASCADE, DB_FK_ACTION_SETNULL,
     * DB_FK_ACTION_SETDEFAULT
     */
    int8_t          delete_rule;
    /** Set whether the constraint can be deferred until commit. @see
     * DB_FK_NOT_DEFERRABLE, DB_FK_DEFERRABLE */
    int8_t          deferrable;
    /** Set whether the constraint is initially deferred until commit. @see
     * DB_FK_CHECK_IMMEDIATE, DB_FK_CHECK_DEFERRED */
    int8_t          check_time;

    /** Number of fields in the foreign key. */
    int8_t          nfields;
    /** List of fields in the foreign key. */
    struct
    {
        /** Field number in the original table. */
        db_fieldno_t    org_field;
        /** Field number in the referenced table. */
        db_fieldno_t    ref_field;
    } fields[ DB_MAX_FOREIGNKEY_FIELD_COUNT ];

} db_foreign_key_def_t;

/** @} */

/** @addtogroup CAPISchemaTable
 *  @{ */ 

/** Table definition.
 * @see db_create_table, db_describe_table, db_tabledef_init,
 * db_tabledef_destroy, db_tabledef_set_tabletype, db_tabledef_set_field_count,
 * db_tabledef_set_fields, db_tabledef_set_index_count,
 * db_tabledef_set_indexes, db_tabledef_set_index
 */
typedef struct db_tabledef_t
{
    db_alloc_t        db_alloc;

    /* mask flags */
/** @cond INTERNAL */
#define _DBTDF_MANAGED_FIELDS  0x00001u  /* fields are allocated from the heap */
#define _DBTDF_MANAGED_INDEXES 0x00002u  /* indexes are allocated from the heap */
#define _DBTDF_MANAGED_FOREIGNKEYS 0x00004u /* foreing keys are allocated from the heap */
#define _DBTDF_INVALID         0x10000u  /* something went wrong during operations */
/** @endcond */

    /** Table type: @see DB_TABLETYPE_DEFAULT, DB_TABLETYPE_KHEAP, DB_TABLETYPE_MEMORY, DB_TABLETYPE_CLUSTERED, etc. */
    db_tabletype_t    table_type;
    /** Name of the table. */
    db_objname_t      table_name [ DB_MAX_TABLE_NAME + 1 ];

    db_fieldno_t      nfields;    /**< Number of fields in the table. */
    db_fielddef_t*    fields;     /**< Array of fields in the table. */

    db_len_t          nindexes;   /**< Number of indexes on the table. */
    db_indexdef_t*    indexes;    /**< Array of indexes on the table. */

    db_len_t              nforeign_keys; /**< Number of foreign keys on the table. */
    db_foreign_key_def_t* foreign_keys;  /**< Array of foreign keys on the table. */
} db_tabledef_t;

DBDLL_API db_result_t        db_fielddef_init(db_fielddef_t*);
DBDLL_API db_result_t        db_fielddef_destroy(db_fielddef_t*);

/** @} */

/** @addtogroup CAPISchemaTable
 *  @{ */ 

DBDLL_API db_result_t        db_tabledef_init(db_tabledef_t*,
                                              db_heap_t heap);
DBDLL_API db_result_t        db_tabledef_destroy(db_tabledef_t*);

DBDLL_API db_result_t        db_tabledef_set_tabletype(db_tabledef_t*,
                                                       db_tabletype_t);

DBDLL_API db_result_t        db_tabledef_set_field_count(db_tabledef_t*,
                                                         db_fieldno_t nfields );
DBDLL_API db_result_t        db_tabledef_set_field (db_tabledef_t*,
                                                    db_fieldno_t nfield,
                                                    const db_fielddef_t*);
DBDLL_API db_result_t        db_tabledef_set_fields(db_tabledef_t*,
                                                    const db_fielddef_t*,
                                                    db_fieldno_t nfields );

/** @} */

/** @addtogroup CAPISchemaIndex
 *  @{ */ 

DBDLL_API db_result_t        db_tabledef_set_index_count(db_tabledef_t*,
                                                         db_len_t nindexes );
DBDLL_API db_result_t        db_tabledef_set_indexes(db_tabledef_t*,
                                                     const db_indexdef_t*,
                                                     db_len_t nindexes );
DBDLL_API db_result_t        db_tabledef_set_index  (db_tabledef_t*,
                                                     db_len_t index,
                                                     const db_indexdef_t*);

/** @} */

/** @addtogroup CAPISchemaTable
 *  @{ */ 

/**
 * @brief Create a table in a database using a table schema definition.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param table
 *   A string containing the name of the table. A table name must start with a
 *   letter and can be followed by one or more letters, numbers, or underscores.
 * @param param
 *   A pointer to a #db_tabledef_t structure that describes the table schema.
 *   Field names must start with a letter and can be followed by one or more
 *   letters, numbers, or underscores.
 * @param flags
 *   Reserved for future use. Set to zero.
 *
 * @invariant <code>0 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_create_table function creates a new table in a database. The table
 * must not already exist.
 * 
 * The table schema is defined by the @p param parameter. A list of field
 * definitions describes the name, type, and size of the table's columns.
 * The following data structures describe a table named "device_parameters":
 * 
 * @snippet device_parameters.h define device_parameters table
 * 
 * The "device_parameters" table is created through a database connection:
 * 
 * @snippet device_parameters.c create device_parameters table
 * 
 * The #db_create_table function does not create indexes, unless the table is
 * clustered, or foreign keys. Use #db_create_index and #db_create_foreign_key
 * to add indexes and foreign keys to the table after it has been created.
 *
 * If @p param->table_type is #DB_TABLETYPE_CLUSTERED, a clustering index must
 * be supplied in @p param->indexes. The index_mode for that index must be set
 * to #DB_CLUSTERING_INDEX | #DB_PRIMARY_INDEX and all index fields must
 * have the flag #DB_NOT_NULL.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL
 *   Invalid database handle, @p table name is @c NULL, @p param table
 *   definition is @c NULL, field in table definition is @c NULL, field count in
 *   table definition @c <=0.
 * - #DB_ENAME        Table name @c table is not in a valid format. 
 * - #DB_EFIELD       Invalid field name.
 * - #DB_ERECORDSIZE  Record size too large for database page size.
 * - #DB_ETABLEEXISTS Table with given name already exists.
 * - #DB_ETABLETYPE   Table type is not supported.
 * - #DB_ETXSTATE
 *   A write transaction is active on connection @p hdb. The transaction must be
 *   committed or rolled back before altering the schema.
 *
 * @see db_drop_table, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_create_table(db_t hdb,
                                             const db_objname_t * table,
                                             const db_tabledef_t * param,
                                             db_flags_t flags);

DBDLL_API db_result_t        db_drop_table(db_t,
                                           const db_objname_t *);

DBDLL_API db_result_t        db_describe_table(db_t,
                                               const db_objname_t *,
                                               db_tabledef_t *,
                                               db_flags_t);

/** @} */

/** @addtogroup CAPISchemaIndex
 *  @{ */ 

/**
 * @brief Create an index on a table using an index schema definition.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param table
 *   A string containing the name of an existing table. A table name must start
 *   with a letter and can be followed by one or more letters, numbers, or
 *   underscores.
 * @param index
 *   A string containing the name of the windex. An index name must start with a
 *   letter and can be followed by one or more letters, numbers, or underscores.
 * @param param
 *   A pointer to a #db_indexdef_t structure that describes the index schema.
 * 
 * @invariant <code>0 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_create_index function adds an index to a database table. An index
 * enables queries to efficiently search for data in a table column or columns.
 * Queries can also use an index to fetch table rows sorted by the index fields.
 * 
 * The table must already exist and an index with the same name or field list
 * must not already exist for that table.
 * 
 * The index schema is defined by the @p param parameter. A list of table field
 * numbers specifies one or more columns to be indexed. The following data
 * structures describe the @c "PK" index on the @c "device_parameters" table:
 * 
 * @snippet device_parameters.h define device_parameters.PK index
 * 
 * The @c "PK" index is created through a database connection:
 * 
 * @snippet device_parameters.c create device_parameters.PK index
 * 
 * The @p param->index_mode can be set to one of three types of indexes:
 * 
 * - #DB_MULTISET_INDEX
 *     The same values can occur in the index multiple times. A multiset
 *     index will never prevent a row from being inserted.
 * 
 * - #DB_UNIQUE_INDEX
 *     The index fields for each row must be unique. The same values cannot
 *     occur in more than one row. However, @c null can occur in more than one
 *     row because @c null is not a value.
 * 
 * - #DB_PRIMARY_INDEX
 *     The primary key index is identical to a unique index, except that
 *     all fields must use the @c DB_NOT_NULL flag. Each table can have at
 *     most one primary key index.
 * 
 * A table can only be altered or dropped when there is no active transaction.
 * If a transaction has been started, #db_commit_tx or #db_abort_tx must be
 * used before #db_create_index can be called.
 *
 * BLOB and time series columns cannot be indexed.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_ENOTABLE Table does not exist.
 * - #DB_EINVAL
 *   Invalid database handle, @p table name is @c NULL, @p index name is
 *   @c NULL, @p param index definition is @c NULL.
 * - #DB_ENAME    Invalid @p index name.
 * - #DB_EFIELD
 *   Number of fields in index definition @c <=0, or index field type is not
 *   allowed.
 * - #DB_EINDEX   Index error. Cannot have multiple indexes on same field list.
 * - #DB_ELOCKED  Table is locked by cursor or concurrent transaction.
 * - #DB_ETXSTATE
 *   A write transaction is active on connection @p hdb. The transaction must be
 *   committed or rolled back before altering the schema.
 *
 * @see db_drop_index, db_describe_index, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_create_index(db_t,
                                             const db_objname_t * table,
                                             const db_objname_t * index,
                                             const db_indexdef_t* param);

DBDLL_API db_result_t        db_drop_index(db_t,
                                           const db_objname_t * table,
                                           const db_objname_t * index);

DBDLL_API db_result_t        db_describe_index(db_t,
                                               const db_objname_t * table,
                                               const db_objname_t * index,
                                               db_indexdef_t *);

/** @} */

/** @addtogroup CAPISchemaConstraint
 *  @{ */ 

DBDLL_API db_result_t        db_tabledef_set_foreign_key_count(db_tabledef_t*, db_len_t);
DBDLL_API db_result_t        db_tabledef_set_foreign_keys(db_tabledef_t*,
                                                          const db_foreign_key_def_t*,
                                                          db_len_t nkeys );
DBDLL_API db_result_t        db_tabledef_set_foreign_key(db_tabledef_t*,
                                                     db_len_t index,
                                                     const db_foreign_key_def_t*);


DBDLL_API db_result_t       db_create_foreign_key(db_t,
                                                  const db_objname_t * table,
                                                  const db_foreign_key_def_t *);

DBDLL_API db_result_t       db_drop_foreign_key(db_t,
                                                  const db_objname_t * table,
                                                  const db_objname_t * fkname);

/** @} */

/* DML */

/* Data Rows */
/** @addtogroup CAPIRow 
 *  @{ */ 

/* Common Routines */
DBDLL_API db_row_t           db_alloc_row(const db_bind_t *,
                                          db_fieldno_t nbinds);

DBDLL_API db_row_t           db_alloc_cursor_row(db_cursor_t);

DBDLL_API db_result_t        db_free_row(db_row_t);
DBDLL_API db_len_t           db_get_field_size(db_row_t, db_fieldno_t);
DBDLL_API db_vartype_t       db_get_field_type(db_row_t, db_fieldno_t);
DBDLL_API db_len_t           db_get_field_len(db_row_t, db_fieldno_t);
DBDLL_API db_result_t        db_set_field_len(db_row_t, db_fieldno_t, db_len_t);
DBDLL_API void *             db_get_field_buffer(db_row_t, db_fieldno_t);

DBDLL_API db_len_t           db_get_field_data(db_row_t,
                                               db_fieldno_t,
                                               db_vartype_t  data_type,
                                               void *        data_ptr,
                                               db_len_t      data_size);

DBDLL_API db_result_t        db_set_field_data(db_row_t,
                                               db_fieldno_t,
                                               db_vartype_t   data_type,
                                               const void *   data_ptr,
                                               db_len_t       data_length);

DBDLL_API int                db_is_null(db_row_t, db_fieldno_t);
DBDLL_API db_result_t        db_set_null(db_row_t, db_fieldno_t);

DBDLL_API db_result_t        db_bind_field(db_row_t hrow, const db_bind_t *);
DBDLL_API db_result_t        db_unbind_field(db_row_t, db_fieldno_t);

/** @} */

/** @addtogroup CAPITableCursor 
 *  @{ */ 

/** Table cursor settings. This structure is used to specify settings when
 * creating a cursor on a table. Once the cursor is created, this structure can
 * be destroyed.
 *
 * @see db_table_cursor_init, db_table_cursor_destroy, db_open_table_cursor
 */
typedef struct db_table_cursor_t
{
    /** Index by which to sort the table. */
    const db_objname_t * index;
    /**
     * Available flags (all can be set):
     * - #DB_SCAN_FORWARD: Allow forward scan.
     * - #DB_SCAN_BACKWARD: Allow backward scan.
     * - #DB_CAN_MODIFY: Update/insert/delete are allowed.
     * - #DB_CAN_BOOKMARK: Bookmarks can be used with the cursor.
     * Select one of the following locking modes:
     * - #DB_LOCK_DEFAULT: Use current transaction's locking mode (default).
     * - #DB_LOCK_SHARED: Obtain shared locks when possible.
     * - #DB_LOCK_EXCLUSIVE: Obtain exclusive locks only.
     * Select one of the following isolation levels:
     * - #DB_DEFAULT_ISOLATION: Use current transaction's isolation level (default).
     * - #DB_READ_COMMITTED: Read committed isolation.
     * - #DB_REPEATABLE_READ: Repeatable read isolation.
     * - #DB_SERIALIZABLE: Serializable isolation.
     */
    db_flags_t flags;

	db_len_t sort_buffer_size;
} db_table_cursor_t;

DBDLL_API db_result_t        db_table_cursor_init(db_table_cursor_t *);
DBDLL_API db_result_t        db_table_cursor_destroy(db_table_cursor_t *);

/** 
 * @brief Obtain a cursor to access table data.
 *
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 *
 * @param hdb
 *   A valid #db_t database connection handle.
 * @param table
 *   A string containing the name of an existing table. A table name must
 *   start with a letter and can be followed by one or more letters, numbers,
 *   or underscores.
 * @param params
 *   (optional) A pointer to a #db_table_cursor_t structure that specifies
 *   additional parameters, or @c NULL.
 *
 * @par Description
 * @parblock
 * The #db_open_table_cursor function opens a database table by name and returns
 * a #db_cursor_t handle. The table cursor is used to read (with
 * #db_fetch_scroll) and write (with #db_insert, #db_update_flags, and
 * #db_delete) data stored in table rows and columns.
 *
 * The table must already exist. Multiple table cursors can be opened through
 * different connections to access the table concurrently. Multiple table
 * cursors can be opened through the same connection for interleaved access to
 * different parts of the same table.
 *
 * When a table cursor is opened with default parameters, the order that rows
 * are fetched from the table cursor is undefined:
 *
 * @snippet device_parameters.c open a device_parameters table cursor
 *
 * When a table cursor is opened with an @p params argument that specifies an
 * index, the order that rows are fetched is determined by the key columns
 * of that index:
 *
 * @snippet device_parameters.c open a device_parameters.PK table cursor
 * @endparblock
 *
 * @return
 * A #db_cursor_t handle. The cursor handle must be closed with
 * #db_close_cursor when no longer needed.
 * @return
 * On failure, returns @c NULL and sets one of the following error codes:
 * - #DB_EINVAL  Invalid database handle or invalid @p params->flags.
 * - #DB_ENAME   A table named @p table does not exist.
 * - #DB_EINDEX  An index named @p params->name does not exist.
 *
 * @see db_close_cursor, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_cursor_t        db_open_table_cursor(db_t hdb,
                                            const db_objname_t * table,
                                            const db_table_cursor_t * params);
/** @} */

/** @addtogroup CAPICursor
 *  @{ */
DBDLL_API db_cursor_t        db_duplicate_cursor(db_cursor_t,
                                          db_flags_t flags);
DBDLL_API db_result_t        db_close_cursor(db_cursor_t);
DBDLL_API db_flags_t         db_get_cursor_flags(db_cursor_t);

DBDLL_API db_fieldno_t       db_find_field(db_cursor_t, const db_objname_t *);
DBDLL_API db_fieldno_t       db_get_field_count(db_cursor_t);
DBDLL_API db_result_t        db_get_field(db_cursor_t,
                                          db_fieldno_t,
                                          db_fielddef_t *);

DBDLL_API int                db_bof(db_cursor_t);
DBDLL_API int                db_eof(db_cursor_t);

/** Use column-wise binding when fetching multiple rows */
#define DB_ROW_BIND_BY_COLUMN 0

/**
 * @brief Bind column buffers before reading data from a cursor with
 * #db_fetch_scroll.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle.
 * @param binds
 *   An array of #db_bind_t absolute field bindings.
 * @param nbinds
 *   Number of elements in the @p binds array.
 * @param row_array_size
 *   For single-row binding, @c 1. Otherwise, the maximum number of rows to
 *   fetch in each call to #db_fetch_scroll.
 * @param row_bind_type
 *   For row-wise bindings, the size of each array element. For column-wise
 *   bindings, #DB_ROW_BIND_BY_COLUMN. For single-row bindings, @p row_bind_type
 *   is ignored.
 * @param [out] num_rows_fetched
 *   (optional) A pointer to a @c size_t variable where the number of rows
 *   fetched can be stored, or @c NULL.
 *
 * @par Description
 * @parblock
 * The #db_bind_columns function defines the buffers into which a rowset will be
 * fetched by subsequent calls to #db_fetch_scroll. Each binding in @p binds
 * associates a cursor field with a C data type, and a column buffer of that
 * type.
 *
 * For single-row binding, each binding must be an absolute binding to a
 * variable or buffer, and @p row_array_size must be exactly @c 1.
 * 
 * A single-row binding for the @c device_parameters table maps table fields to
 * individual variables:
 * 
 * @snippet device_parameters.c bind device_parameters columns
 *
 * For row-wise block binding, each binding must be an absolute binding to a
 * member of first element of a pre-allocated C struct or C++ class array, and
 * @p row_bind_type must be the size of the first element. @p row_array_size
 * is the number of elements in that array.
 *
 * For column-wise block binding, each binding must be an absolute binding to
 * the first element of a pre-allocated array for that column, and
 * @p row_bind_type must be #DB_ROW_BIND_BY_COLUMN. @p row_array_size is the
 * number of elements in each such array, which must be the same for every column.
 *
 * Column bindings can be replaced at any time. Each call to #db_bind_columns
 * replaces all column bindings previously associated with the cursor.
 * @endparblock
 * @warning
 *   The memory address of each column buffer is saved in the cursor. Column
 *   buffers must remain valid until the cursor is closed or #db_bind_columns
 *   is called again.
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL    Number of fields being bound is @c 0, @p binds is not valid.
 * - #DB_EBINDSIZE Invalid bind size in @p binds. Data type and size don't match.
 *
 * @see db_fetch_scroll, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_bind_columns(db_cursor_t hcursor,
                                             const db_bind_t * binds,
                                             db_fieldno_t nbinds,
                                             size_t row_array_size,
                                             size_t row_bind_type,
                                             size_t * num_rows_fetched);

/**
 * @brief Fetch one or more rows into variables previously bound with
 * #db_bind_columns.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle.
 * @param new_position
 *   A #db_seek_position_t constant that specifies where to position the cursor
 *   before fetching rows.
 * @param offset
 *   Number of rows to offset for #DB_SEEK_RELATIVE or #DB_SEEK_ABSOLUTE.
 *   Otherwise, @p offset is ignored. An absolute offset must be positive or @c
 *   0. A relative offset may be negative. 
 * @param [out] num_rows_fetched
 *   (optional) A pointer to an @c int64_t variable where the number of rows
 *   fetch will be stored, or @c NULL.
 * 
 * @pre Before calling #db_fetch_scroll, columns must be bound to the cursor
 * with #db_bind_columns.
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_fetch_scroll function positions the cursor, reads one or more rows,
 * and copies that rowset into variables previously bound to the cursor by
 * #db_bind_columns. If #db_fetch_scroll reads any rows, the cursor is then
 * positioned on the last row fetched. Otherwise, #db_fetch_scroll fails with
 * error #DB_ENOMOREDATA.
 * 
 * To read all data available from the cursor, call #db_fetch_scroll in a loop
 * until it fails with error #DB_ENOMOREDATA, processing the rowset between each
 * call.
 * 
 * For example, to read all columns of the @c "device_parameters" table, first bind
 * columns to a table cursor:
 * 
 * @snippet device_parameters.c bind device_parameters columns
 * 
 * Then position the cursor before the first row:
 * 
 * @snippet device_parameters.c position device_parameters cursor
 * 
 * Finally call #db_fetch_scroll with #DB_SEEK_NEXT in a loop until failure:
 * 
 * @snippet device_parameters.c fetch device_parameters rows
 * 
 * The active transaction must be completed with #db_commit_tx, #db_abort_tx, or
 * #db_disconnect.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_ENOMOREDATA The cursor has no more data to fetch.
 * - #DB_EINVAL      The cursor handle @p hcursor is invalid.
 * - #DB_ESTATE      The cursor does not support the @p new_position seek operation.
 * 
 * @see db_bind_columns, db_execute, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_fetch_scroll(db_cursor_t hcursor,
                                             db_seek_position_t new_position,
                                             int64_t offset,
                                             int64_t * num_rows_fetched);

/**
 * @brief Move a cursor to a new position.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle.
 * @param new_position
 *   A #db_seek_position_t constant that specifies where to position the cursor
 *   before fetching rows.
 * @param offset
 *   Number of rows to offset for #DB_SEEK_RELATIVE or #DB_SEEK_ABSOLUTE.
 *   Otherwise, @p offset is ignored. An absolute offset must be positive or @c
 *   0. A relative offset may be negative. 
 * @param [out] numrows
 *   (optional) A pointer to an @c int64_t variable where the number of rows
 *   advanced will be stored, or @c NULL. A negative value is assigned if the
 *   cursor is moved backward.
 * 
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_set_position function moves a table cursor to a new position,
 * controlled by the @p new_position and @p offset parameters.
 * 
 * If now row exists at the requested position, this function succeeds and
 * a subsequent call to #db_eof or #db_bof will return @c false.
 * 
 * To position a cursor before the first row:
 * 
 * @snippet device_parameters.c position device_parameters cursor
 * 
 * The active transaction must be completed with #db_commit_tx, #db_abort_tx, or
 * #db_disconnect.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL      Invalid @p hursor handle.
 * - #DB_ESTATE      Cursor does not support requested seek operation.
 * 
 * @see get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_set_position(db_cursor_t hcursor,
                                             db_seek_position_t new_position,
                                             int64_t offset,
                                             int64_t * numrows);
DBDLL_API db_result_t        db_check_position(db_cursor_t, db_flags_t, db_flags_t *);

DBDLL_API db_result_t        db_seek_first(db_cursor_t);
DBDLL_API db_result_t        db_seek_next(db_cursor_t);

DBDLL_API db_result_t        db_seek_prior(db_cursor_t);
DBDLL_API db_result_t        db_seek_last(db_cursor_t);
/** @} */

/** @addtogroup CAPITableCursor
 *  @{ */

/**
 * @brief Search for a table row by matching index columns.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle that was opened with an index.
 * @param seek
 *   A #db_seek_t constant that specifies how to compare the table row to the
 *   search values given by @p hkey.
 * @param hrow
 *   A valid #db_row_t handle bound to the search values.
 * @param uobject
 *   (optional) Row data for relative bindings. Use @c NULL if @p hkey does not
 *   contain relative bindings.
 * @param nfields
 *   The first @p nfields fields in the cursor's index will be used to find a
 *   match. Use @c -1 to match all fields in the index.
 * 
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_seek function searches a table by matching index fields in @p hkey
 * related by @p seek. For example, #DB_SEEK_LESS will find a table row for
 * which the value of the key fields are less than the values given in @p hkey.
 * 
 * When more than one row matches the search criteria, the cursor is positioned
 * on the matching row that is adjacent to any non-matching row. For
 * #DB_SEEK_LESS and #DB_SEEK_LESS_OR_EQUAL, use #db_seek_prior to find other
 * matches. For #DB_SEEK_GREATER and #DB_SEEK_GREATER_OR_EQUAL, use
 * #db_seek_next to find other matches.
 * 
 * After opening the @c "device_parameters" table, the following example
 * searches for and updates a row from an @c device_parameters_row_t pointer
 * named @c data:
 * 
 * @snippet device_parameters.c open a device_parameters.PK table cursor
 * @snippet device_parameters.h device_parameters data structure
 * @code
 * int32_t subject_id = 1;
 * @endcode
 * @snippet device_parameters.c update a device_parameters row
 * 
 * The active transaction must be completed with #db_commit_tx, #db_abort_tx, or
 * #db_disconnect.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL      Invalid @p hcursor handle, invalid @p hrow handle,
 *                   or row is missing a required field.
 * - #DB_EINDEX      The @p hcursor table cursor was not opened with an index.
 * - #DB_ENOTFOUND   No table rows match the search criteria.
 *
 * @see db_seek_next, db_seek_first, db_seek_prior, db_seek_fetch <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_seek(db_cursor_t hcursor,
                                     db_seek_t seek,
                                     db_row_t hrow,
                                     db_object_t uobject,
                                     db_fieldno_t nfields);

/**
 * @brief Search for a table row by matching index columns and fetch the row.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle that was opened with an index.
 * @param seek
 *   A #db_seek_t constant that specifies how to compare the table row to the
 *   search values given by @p hkey.
 * @param hkey
 *   A valid #db_row_t handle bound to the search values.
 * @param keyobject
 *   (optional) Row data for relative bindings. Use @c NULL if @p hkey does not
 *   contain relative bindings.
 * @param nfields
 *   The first @p nfields fields in the cursor's index will be used to find a
 *   match. Use @c -1 to match all fields in the index.
 * @param hdestination
 *   Destination for fetched data.
 * @param destinationobject
 *   (optional) Row data for relative bindings. Use @c NULL if @p hdestination
 *   does not contain relative bindings.
 * @param flags
 *   Reserved for future use. Always set to 0.
 * 
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_fetch_seek function searches a table by matching index fields in
 * @p hkey related by @p seek. For example, #DB_SEEK_LESS will find a table row
 * for which the value of the key fields are less than the values given in
 * @p hkey. If a match is found, the cursor is positioned on the best match and
 * the table row is copied into the variables bound to @p hdestination.
 *
 * When more than one row matches the search criteria, the cursor is positioned
 * on the matching row that is adjacent to any non-matching row. For
 * #DB_SEEK_LESS and #DB_SEEK_LESS_OR_EQUAL, use #db_seek_prior to find other
 * matches. For #DB_SEEK_GREATER and #DB_SEEK_GREATER_OR_EQUAL, use
 * #db_seek_next to find other matches.
 * 
 * For example, to search the @c "device_parameters" table on the
 * @c "subject_id" column for the value @c 1 and read the table row into a
 * @c device_parameters_row_t pointer named @c data:
 * 
 * @snippet device_parameters.c open a device_parameters.PK table cursor
 * @snippet device_parameters.h device_parameters data structure
 * @code
 * int32_t subject_id = 1;
 * @endcode
 * @snippet device_parameters.c search for a device_parameters row
 * 
 * The active transaction must be completed with #db_commit_tx, #db_abort_tx, or
 * #db_disconnect.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL      Invalid @p hcursor handle, invalid @p hkey row handle,
 *                   or the row is missing a required field.
 * - #DB_EINDEX      Index not available.
 * - #DB_ENOTFOUND   No rows match the search criteria.
 *
 * @see db_seek_next, db_seek_prior, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_fetch_seek(db_cursor_t hcursor,
                                     db_seek_t seek,
                                     db_row_t hkey,
                                     db_object_t keyobject,
                                     db_fieldno_t nfields,
                                     db_row_t hdestination,
                                     db_object_t destinationobject,
                                     db_flags_t flags);
/** @} */

/** @addtogroup CAPICursor
 *  @{ */
DBDLL_API db_result_t        db_fetch_next(db_cursor_t hcursor,
                                           db_row_t hdestination,
                                           db_object_t destinationobject,
                                           db_flags_t flags);
/** @} */

/** @addtogroup CAPICursor
 *  @{ */
DBDLL_API db_result_t        db_fetch(db_cursor_t,
                                      db_row_t,
                                      db_object_t);
/** @} */

/** @addtogroup CAPITableCursor
 *  @{ */

/**
 * @brief Insert data into a table row.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle.
 * @param hrow 
 *   A valid #db_row_t application row handle with bindings for zero or more
 *   table fields. Unbound fields will be treated as @c null.
 * @param uobject 
 *   (optional) Row data for relative bindings. Use @c NULL if @p hrow does not
 *   contain relative bindings.
 * @param flags 
 *   One of the following flags:
 *    - #DB_INSERT_SEEK_NEW  Seek to the newly inserted record.
 *    - @c 0                 Remain at the current cursor position.
 * 
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 *
 * @par Description
 * @parblock
 * The #db_insert function inserts the data in @p hrow into the table associated
 * with the @p hcursor cursor handle. With the #DB_INSERT_SEEK_NEW flag, the
 * cursor will then be positioned on the inserted row.
 * 
 * After opening the @c "device_parameters" table, the following example inserts
 * a row from an @c device_parameters_row_t pointer named @c data:
 * 
 * @snippet device_parameters.c open a device_parameters.PK table cursor
 * @snippet device_parameters.h device_parameters data structure
 * @snippet device_parameters.c insert into device_parameters table
 * 
 * Changes to the database will not be saved until the active transaction is
 * committed with #db_commit_tx.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL     Invalid @p hcursor handle, invalid @p hrow handle.
 * - #DB_ESTATE     The cursor does not support insert operations.
 * - #DB_EINDVALUE  Invalid length indicator @c *ind_ptr value in row.
 * - #DB_ENULLFIELD
 *   Insert would violate a NOT NULL constraint. Use a value that is not
 *   @c null.
 * 
 * @see db_fetch, db_update, db_delete, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_insert(db_cursor_t hcursor,
                                       db_row_t hrow,
                                       db_object_t uobject,
                                       db_flags_t flags);

/**
 * @brief Delete the current row of a table cursor.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle.
 * @param flags
 *   One of the following flags:
 *   - #DB_DELETE_SEEK_PRIOR  After row deletion, seek to the record preceding deleted one.
 *   - #DB_DELETE_SEEK_NEXT   After row deletion, seek to the record following deleted one.
 *   - @c 0                   After row deletion, cursor position is undefined.
 * 
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_delete function deletes the table row at the current @p hcursor
 * position.
 * 
 * After opening the @c "device_parameters" table, the following example locates
 * and removes a row:
 * 
 * @snippet device_parameters.c open a device_parameters.PK table cursor
 * @snippet device_parameters.c delete a device_parameters row
 * 
 * Changes to the database will not be saved until the active transaction is
 * committed with #db_commit_tx.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL    Cursor handle @p hcursor is invalid.
 * - #DB_ESTATE    The cursor does not support delete operations.
 *
 * @see db_insert, db_update_flags, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_delete(db_cursor_t hcursor,
                                       db_flags_t flags);

/**
 * @brief Update the current row of a table cursor.
 * 
 * @par Headers
 * @code
 * #include <ittia/db/db_tables.h>
 * @endcode
 * 
 * @param hcursor 
 *   A valid #db_cursor_t table cursor handle.
 * @param hrow
 *   A valid #db_row_t application row handle with bindings for one or more
 *   table fields. Unbound fields will not be updated.
 * @param uobject
 *   (optional) Row data for relative bindings. Use @c NULL if @p hrow does not
 *   contain relative bindings.
 * @param flags
 *   One of the following flags:
 *   - #DB_UPDATE_SEEK_NEW    Cursor position after update is the new position of the same row.
 *   - #DB_UPDATE_SEEK_NEXT   Cursor position after update is the next row before update.
 *   - #DB_UPDATE_SEEK_PRIOR  Cursor position after update is the previous row before update.
 *   - @c 0                   Cursor position after update is undefined.
 * 
 * @post <code>1 == #db_is_active_tx(@a hdb)</code>
 * 
 * @par Description
 * @parblock
 * The #db_update_flags function updates the contents of table row at the
 * current @p hcursor position. Data is copied from the variables bound to @p
 * hrow into the table. Only bound fields are updated.
 * 
 * If an indexed field is updated, the table row's position in the table cursor
 * may change. The @p flags parameter specifies where to position the cursor
 * after the update.
 * 
 * After opening the @c "device_parameters" table, the following example
 * searches for and updates a row from an @c device_parameters_row_t pointer
 * named @c data:
 * 
 * @snippet device_parameters.c open a device_parameters.PK table cursor
 * @snippet device_parameters.h device_parameters data structure
 * @code
 * int32_t subject_id = 1;
 * @endcode
 * @snippet device_parameters.c update a device_parameters row
 * 
 * Changes to the database will not be saved until the active transaction is
 * committed with #db_commit_tx.
 * @endparblock
 *
 * @return
 * @c DB_OK when successful.
 * @return
 * On failure, returns @c DB_FAIL and sets one of the following error codes:
 * - #DB_EINVAL    Invalid @p hcursor handle, invalid @p hrow handle.
 * - #DB_ESTATE    The cursor does not support update operations.
 *
 * @see db_insert, db_delete, <br>
 * get_db_error, clear_db_error, Errors
 */
DBDLL_API db_result_t        db_update_flags(db_cursor_t hcursor,
                                             db_row_t hrow,
                                             db_object_t uobject,
                                             db_flags_t flags);

DBDLL_API db_result_t        db_set_range(db_cursor_t  h,
                                          db_row_t     low_row,
                                          db_object_t  low_object,
                                          db_fieldno_t low_fields,
                                          db_row_t     high_row,
                                          db_object_t  high_object,
                                          db_fieldno_t high_fields );


/** @} */

/** @addtogroup CAPISequence
 *  @{ */
DBDLL_API db_sequence_t      db_open_sequence(db_t, const db_objname_t *);
DBDLL_API db_sequence_t      db_duplicate_sequence(db_sequence_t);
DBDLL_API db_result_t        db_close_sequence(db_sequence_t);

DBDLL_API db_result_t        db_next_sequence(db_sequence_t,
                                              db_seqvalue_t*);

DBDLL_API db_result_t        db_curr_sequence(db_sequence_t,
                                              db_seqvalue_t*);
/** @} */

/** @addtogroup CAPIRow
 *  @{ */ 
DBDLL_API db_result_t        db_bind_init(db_bind_t*);
DBDLL_API db_result_t        db_bind_destroy(db_bind_t*);
/** @} */

C_HEADER_END

/** @name Lock Type
 *  @{ */
/** @ingroup CAPILock */
#ifndef _DB_OMIT_LOCK_MODE_NAMES
/** Default lock mode. */
#define DB_LOCK_DEFAULT          0x00000000u
/** Obtain shared locks when possible. */
#define DB_LOCK_SHARED           0x00000001u
/** Obtain exclusive locks only. */
#define DB_LOCK_EXCLUSIVE        0x00000002u
/** Bitwise mask for lock type flags. */
#define DB_LOCK_MODE_MASK        0x00000003u
#endif
/** @} */

/** @name Cursor Capability Flags
 *  @{ */
/** @ingroup CAPICursor */
#ifndef _DB_OMIT_CURSOR_NAMES
/** Update/insert/delete are allowed. */
#define DB_CAN_MODIFY            0x00000100u
/** Bookmarks can be used with the cursor. */
#define DB_CAN_BOOKMARK          0x00000200u
/** Bitwise mask for cursor capability flags. */
#define DB_CURSOR_MASK           0x00000300u
#endif
/** @} */

/** @name Cursor Scan Flags
 *  @{ */
/** @ingroup CAPICursor */
#ifndef _DB_OMIT_SCAN_NAMES
/** Allow forward scan. */
#define DB_SCAN_FORWARD          0x00000004u
/** Allow backward scan. */
#define DB_SCAN_BACKWARD         0x00000008u
/** Bitwise mask for cursor scan flags. */
#define DB_SCAN_MASK             0x0000000Cu
#endif
/** @} */

/** @name Transaction Isolation Levels
 *  @{ */
/** @ingroup CAPITransaction */
#ifndef _DB_OMIT_ISOLATION_NAMES
/** Default isolation mode. */
#define DB_DEFAULT_ISOLATION     0x00000000u
/** Read committed isolation. */
#define DB_READ_COMMITTED        0x00000010u
/** Repeatable read isolation. */
#define DB_REPEATABLE_READ       0x00000020u
/** Serializable isolation. */
#define DB_SERIALIZABLE          0x00000030u
/** Bitwise mask for isolation level flags. */
#define DB_ISOLATION_MASK        0x000000F0u
#endif
/** @} */

/** @name Index Mode
 *  @{ */
/** @ingroup CAPISchemaIndex */
#ifndef _DB_OMIT_INDEX_NAMES
/** Multiset (non-unique) index. */
#define DB_MULTISET_INDEX        0x00000000u
/** Unique index. */
#define DB_UNIQUE_INDEX          0x20000000u
/** Primary key index. */
#define DB_PRIMARY_INDEX         0x30000000u

/** Numbered index. @see db_get_row_num. */
#define DB_NUMBERED_INDEX        0x40000000u
/** The index used to cluster a table. @see DB_TABLETYPE_CLUSTERED. */
#define DB_CLUSTERING_INDEX      0x08000000u
/** Bitwise mask for index mode flags. */
#define DB_INDEX_MODE_MASK       0x30000000u
/** Bitwise mask for index mode and option flags. */
#define DB_INDEX_MASK            (DB_INDEX_MODE_MASK | DB_NUMBERED_INDEX | DB_CLUSTERING_INDEX)
#endif
/** @} */

/** @name Insert Flags
 *  @{ */
/** @ingroup CAPITableCursor */
#ifndef _DB_OMIT_INSERT_FLAG_NAMES
/* insert flags */
/** Move the cursor position to the inserted record. */
#define DB_INSERT_SEEK_NEW       1u
/** Bitwise mask for #db_insert flags. */
#define DB_INSERT_SEEK_MASK      0x07u
#endif
/** @} */

/** @name Update Flags
 *  @{ */
/** @ingroup CAPITableCursor */
#ifndef _DB_OMIT_UPDATE_FLAG_NAMES
/** Move the cursor position to the new position of the current record, if the
 * record's position has changed after the update. */
#define DB_UPDATE_SEEK_NEW       1u
/** Move the cursor position to the next record, based on the position of the
 * record before the update. */
#define DB_UPDATE_SEEK_NEXT      2u
/** Move the cursor position to the previous record, based on the position of
 * the record before the update. */
#define DB_UPDATE_SEEK_PRIOR     3u
/** Bitwise mask for #db_update_flags flags. */
#define DB_UPDATE_SEEK_MASK      0x07
#endif
/** @} */

/** @name Delete Flags
 *  @{ */
/** @ingroup CAPITableCursor */
#ifndef _DB_OMIT_DELETE_FLAG_NAMES
/* delete  flags */
/** Move the cursor position to the next record. */
#define DB_DELETE_SEEK_NEXT      1u
/** Move the cursor position to the prior record. */
#define DB_DELETE_SEEK_PRIOR     2u
/** Bitwise mask for #db_delete flags. */
#define DB_DELETE_SEEK_MASK      0x07u
/** Bulk delete the entire range of records currently visible to the cursor. */
#define DB_DELETE_FULL_RANGE     0x10u
#endif
/** @} */

/** @name Length Indicator Values
 *  @{ */
/** @ingroup CAPIRow */
#ifndef _DB_OMIT_BIND_NAMES
/** Indicates that the field is NULL. */
#define DB_FIELD_NULL            DB_LEN_CONST(-1)
/** Treat field as a NULL-terminated string. */
#define DB_NTS                   DB_LEN_CONST(-3)
/** For internal use only. */
#define DB_BLOB_CHSIZE           DB_LEN_CONST(-4)
/** Manage length automatically. */
#define DB_AUTOFIELD             DB_LEN_CONST(-5)
#endif
/** @} */

/** @name Bind Types
 *  @{ */
/** @ingroup CAPIRow */
#ifndef _DB_OMIT_BIND_NAMES
/** Relative binding using memory offset */
#define DB_BIND_RELATIVE         0x00001u
/** Absolute binding using memory address */
#define DB_BIND_ABSOLUTE         0x00000u
/** Late bind type (for internal use only) */
#define DB_BIND_LATE_BINDING     0x80000u

/** Bitwise mask for bind type. */
#define DB_BIND_MASK (DB_BIND_ABSOLUTE | DB_BIND_RELATIVE | DB_BIND_LATE_BINDING)
#endif
/** @} */

#ifndef _DB_OMIT_MISC_NAMES
/** Use the original flags when a cursor is duplicated. @see db_duplicate_cursor */
#define DB_DUPLICATE_SAME_FLAGS  (-1)
#endif

/** @name C Language Data Type Tags
 *  @{ */
#ifndef _DB_OMIT_VARTYPE_TAG_NAMES

#define DB_VARTYPE_SINT8_TAG       (1)
#define DB_VARTYPE_UINT8_TAG       (2)
#define DB_VARTYPE_SINT16_TAG      (3)
#define DB_VARTYPE_UINT16_TAG      (4)
#define DB_VARTYPE_SINT32_TAG      (5)
#define DB_VARTYPE_UINT32_TAG      (6)
#define DB_VARTYPE_SINT64_TAG      (7)
#define DB_VARTYPE_UINT64_TAG      (8)

#define DB_VARTYPE_FLOAT32_TAG     (9)
#define DB_VARTYPE_FLOAT64_TAG    (10)

#define DB_VARTYPE_DATE_TAG       (13)
#define DB_VARTYPE_TIME_TAG       (14)
#define DB_VARTYPE_DATETIME_TAG   (15)
#define DB_VARTYPE_TIMESTAMP_TAG  (16)
#define DB_VARTYPE_TIMESTAMP_USEC_TAG (42)

#define DB_VARTYPE_ANSISTR_TAG    (17)
#define DB_VARTYPE_UTF8STR_TAG    (22)
#define DB_VARTYPE_UTF16STR_TAG   (18)
#define DB_VARTYPE_UTF32STR_TAG   (19)

#define DB_VARTYPE_BINARY_TAG     (20)
#define DB_VARTYPE_BLOB_TAG       (21)
#define DB_VARTYPE_TIME_SERIES_TAG (43)
#define DB_VARTYPE_BOOLEAN_TAG    (23)

#define DB_VARTYPE_INTERVAL_DAY_TO_SECOND_TAG            (27)
#define DB_VARTYPE_INTERVAL_YEAR_TO_MONTH_TAG            (28)

#define DB_VARTYPE_UNDEFINED_TAG  (44)

#endif

/** @} */

/** @name C Language Data Type Identifiers
 *  @{ */
/** @ingroup CAPIDataTypes */
#ifndef _DB_OMIT_VARTYPE_NAMES
/** Signed 8-bit integer variable type. C data type: int8_t. @see db_vartype_t */
#define DB_VARTYPE_SINT8          DB_VARTYPE_CONST(DB_VARTYPE_SINT8_TAG)
/** Unsigned 8-bit integer variable type. C data type: uint8_t. @see db_vartype_t */
#define DB_VARTYPE_UINT8          DB_VARTYPE_CONST(DB_VARTYPE_UINT8_TAG)
/** Signed 16-bit integer variable type. C data type: int16_t. @see db_vartype_t */
#define DB_VARTYPE_SINT16         DB_VARTYPE_CONST(DB_VARTYPE_SINT16_TAG)
/** Unsigned 16-bit integer variable type. C data type: uint16_t. @see db_vartype_t */
#define DB_VARTYPE_UINT16         DB_VARTYPE_CONST(DB_VARTYPE_UINT16_TAG)
/** Signed 32-bit integer variable type. C data type: int32_t. @see db_vartype_t */
#define DB_VARTYPE_SINT32         DB_VARTYPE_CONST(DB_VARTYPE_SINT32_TAG)
/** Unsigned 32-bit integer variable type. C data type: uint32_t. @see db_vartype_t */
#define DB_VARTYPE_UINT32         DB_VARTYPE_CONST(DB_VARTYPE_UINT32_TAG)
/** Signed 64-bit integer variable type. C data type: int64_t. @see db_vartype_t */
#define DB_VARTYPE_SINT64         DB_VARTYPE_CONST(DB_VARTYPE_SINT64_TAG)
/** Unsigned 64-bit integer variable type. C data type: uint64_t. @see db_vartype_t */
#define DB_VARTYPE_UINT64         DB_VARTYPE_CONST(DB_VARTYPE_UINT64_TAG)

/** 32-bit floating point variable type. C data type: #db_float32_t. @see db_vartype_t */
#define DB_VARTYPE_FLOAT32        DB_VARTYPE_CONST(DB_VARTYPE_FLOAT32_TAG)
/** 64-bit floating point variable type. C data type: #db_float64_t. @see db_vartype_t */
#define DB_VARTYPE_FLOAT64        DB_VARTYPE_CONST(DB_VARTYPE_FLOAT64_TAG)

/** Date variable type. C data type: db_date_t. @see db_vartype_t */
#define DB_VARTYPE_DATE           DB_VARTYPE_CONST(DB_VARTYPE_DATE_TAG)
/** Time variable type with seconds precision. C data type: #db_time_t. @see db_vartype_t */
#define DB_VARTYPE_TIME           DB_VARTYPE_CONST(DB_VARTYPE_TIME_TAG)
/** Date and time variable type with seconds precision. C data type: #db_datetime_t. @see db_vartype_t */
#define DB_VARTYPE_DATETIME       DB_VARTYPE_CONST(DB_VARTYPE_DATETIME_TAG)
/** Timestamp variable type with microsecond precision. C data type: #db_timestamp_t. @see db_vartype_t */
#define DB_VARTYPE_TIMESTAMP      DB_VARTYPE_CONST(DB_VARTYPE_TIMESTAMP_TAG)
/** Timestamp variable type with microsecond precision. C data type: #db_timestamp_usec_t. @see db_vartype_t */
#define DB_VARTYPE_TIMESTAMP_USEC DB_VARTYPE_CONST(DB_VARTYPE_TIMESTAMP_USEC_TAG)

/** ANSI character string variable type with system default encoding. C data type: #db_ansi_t*. @see db_vartype_t */
#define DB_VARTYPE_ANSISTR        DB_VARTYPE_CONST(DB_VARTYPE_ANSISTR_TAG)
/** Unicode character string variable type with UTF-8 encoding. C data type: #db_utf8_t*. @see db_vartype_t */
#define DB_VARTYPE_UTF8STR        DB_VARTYPE_CONST(DB_VARTYPE_UTF8STR_TAG)
/** Unicode character string variable type with UTF-16 encoding. C data type: #db_utf16_t*. @see db_vartype_t */
#define DB_VARTYPE_UTF16STR        DB_VARTYPE_CONST(DB_VARTYPE_UTF16STR_TAG)
/** Unicode character string variable type with UTF-32 encoding. C data type: #db_utf32_t*. @see db_vartype_t */
#define DB_VARTYPE_UTF32STR        DB_VARTYPE_CONST(DB_VARTYPE_UTF32STR_TAG)

/** Binary data column. @see db_vartype_t */
#define DB_VARTYPE_BINARY         DB_VARTYPE_CONST(DB_VARTYPE_BINARY_TAG)
/** Binary large object variable type. C data type: #db_blob_t. @see db_vartype_t */
#define DB_VARTYPE_BLOB           DB_VARTYPE_CONST(DB_VARTYPE_BLOB_TAG)
/** Time series large object variable type. C data type: #db_time_series_t. @see db_vartype_t */
#define DB_VARTYPE_TIME_SERIES    DB_VARTYPE_CONST(DB_VARTYPE_TIME_SERIES_TAG)

/** Boolean data column. */
#define DB_VARTYPE_BOOLEAN        DB_VARTYPE_CONST(DB_VARTYPE_BOOLEAN_TAG)

/** Number of microseconds in a day to second time interval. C data type: #db_interval_t. @see db_vartype_t */
#define DB_VARTYPE_INTERVAL_DAY_TO_SECOND            DB_VARTYPE_CONST(DB_VARTYPE_INTERVAL_DAY_TO_SECOND_TAG)
/** Number of months in a year to month time interval. C data type: #db_interval_t. @see db_vartype_t */
#define DB_VARTYPE_INTERVAL_YEAR_TO_MONTH            DB_VARTYPE_CONST(DB_VARTYPE_INTERVAL_YEAR_TO_MONTH_TAG)

/** Unknown variable type. @see db_vartype_t */
#define DB_VARTYPE_UNDEFINED      DB_VARTYPE_CONST(DB_VARTYPE_UNDEFINED_TAG)

/** Evaluates to the variable type that matches wchar_t on this platform.
 *
 * @note Use of this macro on a platform that does not support wchar_t will
 * result in a compile error.
 *
 * @see db_vartype_t, DB_VARTYPE_UTF16STR, DB_VARTYPE_UTF32STR
 */
#define DB_VARTYPE_WCHARSTR (sizeof(wchar_t) == sizeof(db_utf16_t) ? DB_VARTYPE_UTF16STR : DB_VARTYPE_UTF32STR)

#endif
/** @} */

#ifndef _DB_OMIT_DESCRIBE_TABLE_NAMES
/** Obtain information about fields. */
#define DB_DESCRIBE_TABLE_FIELDS       0x00001u
/** Obtain information about indexes. */
#define DB_DESCRIBE_TABLE_INDEXES      0x00002u
/** Obtain information about foreign keys. */
#define DB_DESCRIBE_TABLE_FOREIGN_KEYS 0x00004u
#define DB_DESCRIBE_TABLE_MASK         0x00007u
#endif

/** @name Data Binding
 *  @{ */
/** @ingroup CAPIRow */

/** Get the dimension of a static array. The dimension is computed at
 * compile-time, so this value can be used as a constant. */
#define DB_ARRAY_DIM(x) (sizeof(x) / sizeof(x[0]))

/** Bind to the offset of a member variable within a struct. Use this macro to initialize a db_bind_t structure for relative binding. */
#define DB_BIND_STRUCT_MEMBER(field_no, type, bind_struct, member) { field_no, type, DB_BIND_OFFSET(bind_struct, member), DB_BIND_SIZE(bind_struct, member), -1, DB_BIND_RELATIVE }

/** Bind to the address of a non-pointer data type. Use this macro to initialize a db_bind_t structure for absolute binding. */
#define DB_BIND_VAR(field_no, type, var)       { field_no, type, DB_BIND_ADDRESS(&var), sizeof(var), DB_BIND_ADDRESS(NULL), DB_BIND_ABSOLUTE }

/** Bind to the address of a statically allocated array or string. Size is determined by the compiler. Use this macro to initialize a db_bind_t structure for absolute binding. */
#define DB_BIND_STR(field_no, type, var)       { field_no, type, DB_BIND_ADDRESS(var),  sizeof(var), DB_BIND_ADDRESS(NULL), DB_BIND_ABSOLUTE }

/** Bind to a dynamically allocated pointer with a specified size in bytes. Use this macro to initialize a db_bind_t structure for absolute binding. */
#define DB_BIND_PTR(field_no, type, var, size) { field_no, type, DB_BIND_ADDRESS(var),  size,        DB_BIND_ADDRESS(NULL), DB_BIND_ABSOLUTE }

/** Bind to the offset of a member variable and its length indicator within a struct. Use this macro to initialize a db_bind_t structure for relative binding. */
#define DB_BIND_STRUCT_MEMBER_IND(field_no, type, bind_struct, value, ind) { field_no, type, DB_BIND_OFFSET(bind_struct, value), DB_BIND_SIZE(bind_struct, value), DB_BIND_OFFSET(bind_struct, ind), DB_BIND_RELATIVE }

/** Bind to the address of a non-pointer data type and its length indicator. Use this macro to initialize a db_bind_t structure for absolute binding. */
#define DB_BIND_VAR_IND(field_no, type, var, ind)       { field_no, type, DB_BIND_ADDRESS(&var), sizeof(var), DB_BIND_ADDRESS(ind), DB_BIND_ABSOLUTE }

/** Bind to the address of a statically allocated array or string and its length indicator. Size is determined by the compiler. Use this macro to initialize a db_bind_t structure for absolute binding. */
#define DB_BIND_STR_IND(field_no, type, var, ind)       { field_no, type, DB_BIND_ADDRESS(var),  sizeof(var), DB_BIND_ADDRESS(ind), DB_BIND_ABSOLUTE }

/** Bind to a dynamically allocated pointer with a specified size in bytes and its length indicator. Use this macro to initialize a db_bind_t structure for absolute binding. */
#define DB_BIND_PTR_IND(field_no, type, var, size, ind) { field_no, type, DB_BIND_ADDRESS(var),  size,        DB_BIND_ADDRESS(ind), DB_BIND_ABSOLUTE }

/** @} Data Binding */

#endif /* ITTIA_DB_TABLES_H */
