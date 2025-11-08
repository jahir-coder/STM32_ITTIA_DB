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
/*  http://www.ittia.com                                                  */
/*                                                                        */
/*                                                                        */
/**************************************************************************/

/** @file
 *
 * The ITTIA DB Tables C API.
 *
 * @copydoc CAPI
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
/** Flag bits data type. */
typedef int32_t        db_flags_t;
/** Variable address data type. @see db_bind_t::data_ptr, db_bind_t::data_ind */
typedef intptr_t       db_addr_t;
/** API version type. @see db_init_ex */
typedef uint16_t       db_api_t;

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

#if DB_API_VER >= DB_API_10F
typedef enum
{
    DB_SEEK_BEFORE_FIRST,
    DB_SEEK_FIRST,
    DB_SEEK_NEXT,
    DB_SEEK_PRIOR,
    DB_SEEK_LAST,
    DB_SEEK_AFTER_LAST,

    DB_SEEK_RELATIVE,
    DB_SEEK_ABSOLUTE
} db_seek_position_t;

#define DB_IS_BEFORE_FIRST  (1)
#define DB_IS_AFTER_LAST    (2)
#endif

/** @name Data Types
 *  @{ */
/** @ingroup CAPIDataTypes */
typedef char        db_ansi_t;    /**< ANSI string character type. */
typedef uint8_t     db_utf8_t;    /**< UTF8 string character type. */
typedef uint16_t    db_utf16_t;   /**< UTF16 string character type. */
typedef uint32_t    db_utf32_t;   /**< UTF32 string character type. */
typedef float32_t   db_float32_t; /**< 32-bit floating point type. */
typedef float64_t   db_float64_t; /**< 64-bit floating point type. */
typedef db_bool_t   db_boolean_t; /**< Boolean type. */

typedef int32_t     db_fieldno_t; /**< Field index number data type. */

typedef void *      db_object_t;  /**< Bound object data type. */
typedef int32_t     db_rep_address_t;  /**< Replication address type. */
/** @} Data Types */

/**
 * BLOB access data type. A field is bound to this data structure to obtain
 * access to the data in a BLOB field. Set #offset and #chunk_size to select
 * the portion of the blob that should be read or written by #db_fetch or
 * #db_update. The data will be read from or written to the memory addressed by
 * chunk_data.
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
/** @returns The size of the variable named @a member in a struct of given @a type.
 * @see db_bind_t::data_size */
#define DB_BIND_SIZE(type,member)   sizeof(((type*)DB_STATIC_CAST_ADDRESS)->member)

/** @returns The address offset of the variable named @a member in a struct of
 * given @a type.
 * @see db_bind_t::data_ptr, db_bind_t::data_ind */
#define DB_BIND_OFFSET(type,member) (((db_addr_t)&(((type*)DB_STATIC_CAST_ADDRESS)->member))-DB_STATIC_CAST_ADDRESS)

/** @returns The pointer given as @a var cast as a binding address.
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

#if DB_API_VER >= DB_API_100
    db_fieldno_t   field_no;
    db_vartype_t   data_type;
    db_addr_t      data_ptr;
    db_len_t       data_size;
    db_addr_t      data_ind;

    uint32_t       data_flags;
#endif

} db_bind_t;

/** @addtogroup CAPITransaction
 *  @{ */

DBDLL_API db_result_t        db_begin_tx(db_t, db_flags_t);
DBDLL_API db_result_t        db_commit_tx(db_t, db_flags_t);
DBDLL_API db_result_t        db_abort_tx(db_t, db_flags_t);
DBDLL_API db_result_t        db_flush_tx(db_t, db_flags_t);
#if DB_API_VER >= DB_API_105
DBDLL_API int                db_is_active_tx(db_t);
#endif

DBDLL_API db_result_t        db_set_tx_default(db_t, db_flags_t);
DBDLL_API db_flags_t         db_get_tx_default(db_t);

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

#if DB_API_VER >= DB_API_100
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
#endif

} db_seqdef_t;

/* seqdef helpers */
DBDLL_API db_result_t        db_seqdef_init(db_seqdef_t*);
DBDLL_API db_result_t        db_seqdef_destroy(db_seqdef_t*);

/* sequence handling */
DBDLL_API db_result_t        db_create_sequence(db_t,
                                                const db_objname_t *,
                                                const db_seqdef_t *);

DBDLL_API db_result_t        db_drop_sequence(db_t, const db_objname_t *);
#if DB_API_VER >= DB_API_110
DBDLL_API db_result_t        db_rename_sequence(db_t,
                                                const db_objname_t * old_name,
                                                const db_objname_t * new_name);
#endif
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

#if DB_API_VER >= DB_API_100
    /** Number of the table field to include in the index. */
    db_fieldno_t   fieldno;
    /** Field flags: reserved for future use */
    db_flags_t     field_flags;
#endif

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

#if DB_API_VER >= DB_API_100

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
     * - #DB_NUMBERED_INDEX
     * - #DB_CLUSTERING_INDEX
     */
    db_flags_t        index_mode;
    db_fieldno_t      nfields; /**< Number of indexed fields. */
    db_indexfield_t * fields;  /**< Array of indexes fields. */
#endif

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
#if DB_API_VER >= DB_API_103
    /** Memory table, stored on in-memory storage. */
    DB_TABLETYPE_MEMORY    = 2,
    /** Clustered table, stored on disk and grouped by a clustering index. */
    DB_TABLETYPE_CLUSTERED = 3,
#endif
#if DB_API_VER >= DB_API_111
    /** Snapshot isolation table, stored on disk and grouped by a clustering index. */
    DB_TABLETYPE_SNAPSHOT  = 4,
    /** Circular sequential table. */
    DB_TABLETYPE_CIRCULAR  = 5,
    /** Record table. */
    DB_TABLETYPE_RECORD    = 6,
#endif
} db_tabletype_t;
#endif

/** @} */

/** @addtogroup CAPISchemaConstraint
 *  @{ */ 

#if DB_API_VER >= DB_API_10A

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

#endif /* DB_API_10A */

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

#if DB_API_VER >= DB_API_100
    /* mask flags */
/** @cond INTERNAL */
#define _DBTDF_MANAGED_FIELDS  0x00001u  /* fields are allocated from the heap */
#define _DBTDF_MANAGED_INDEXES 0x00002u  /* indexes are allocated from the heap */
#define _DBTDF_MANAGED_FOREIGNKEYS 0x00004u /* foreing keys are allocated from the heap */
#define _DBTDF_INVALID         0x10000u  /* something went wrong during operations */
/** @endcond */

    /** Table type: @see DB_TABLETYPE_DEFAULT, DB_TABLETYPE_KHEAP, DB_TABLETYPE_MEMORY, DB_TABLETYPE_CLUSTERED. */
    db_tabletype_t    table_type;
    /** Name of the table. */
    db_objname_t      table_name [ DB_MAX_TABLE_NAME + 1 ];

    db_fieldno_t      nfields;    /**< Number of fields in the table. */
    db_fielddef_t*    fields;     /**< Array of fields in the table. */

    db_len_t          nindexes;   /**< Number of indexes on the table. */
    db_indexdef_t*    indexes;    /**< Array of indexes on the table. */
#endif

#if DB_API_VER >= DB_API_10A
    db_len_t              nforeign_keys; /**< Number of foreign keys on the table. */
    db_foreign_key_def_t* foreign_keys;  /**< Array of foreign keys on the table. */
#endif /* DB_API_10A */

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

/* table handling */
DBDLL_API db_result_t        db_create_table(db_t,
                                             const db_objname_t *,
                                             const db_tabledef_t *,
                                             db_flags_t);

DBDLL_API db_result_t        db_drop_table(db_t,
                                           const db_objname_t *);

DBDLL_API db_result_t        db_describe_table(db_t,
                                               const db_objname_t *,
                                               db_tabledef_t *,
                                               db_flags_t);

/** @} */

/** @addtogroup CAPISchemaIndex
 *  @{ */ 

DBDLL_API db_result_t        db_create_index(db_t,
                                             const db_objname_t * table,
                                             const db_objname_t * index,
                                             const db_indexdef_t*);

DBDLL_API db_result_t        db_drop_index(db_t,
                                           const db_objname_t * table,
                                           const db_objname_t * index);

DBDLL_API db_result_t        db_describe_index(db_t,
                                               const db_objname_t * table,
                                               const db_objname_t * index,
                                               db_indexdef_t *);

/** @addtogroup CAPISchemaConstraint
 *  @{ */ 

#if DB_API_VER >= DB_API_10A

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
#endif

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
#if DB_API_VER >= DB_API_106
DBDLL_API db_flags_t         db_get_field_flags(db_row_t hrow, db_fieldno_t nfield );
#endif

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

#if DB_API_VER >= DB_API_100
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
#endif

#if DB_API_VER >= DB_API_105
	db_len_t sort_buffer_size;
#endif
} db_table_cursor_t;

DBDLL_API db_result_t        db_table_cursor_init(db_table_cursor_t *);
DBDLL_API db_result_t        db_table_cursor_destroy(db_table_cursor_t *);

DBDLL_API db_cursor_t        db_open_table_cursor(db_t,
                                            const db_objname_t * table,
                                            const db_table_cursor_t *);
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

#if DB_API_VER >= DB_API_113
/** Use column-wise binding when fetching multiple rows */
#define DB_ROW_BIND_BY_COLUMN 0

DBDLL_API db_result_t        db_bind_columns(db_cursor_t, const db_bind_t *, db_fieldno_t nbinds, size_t row_array_size, size_t row_bind_type, size_t * num_rows_fetched);

DBDLL_API db_result_t        db_fetch_scroll(db_cursor_t hcursor, db_seek_position_t, int64_t offset, int64_t * num_rows_fetched);

#endif

#if DB_API_VER >= DB_API_10F
DBDLL_API db_result_t        db_set_position(db_cursor_t, db_seek_position_t, int64_t offset, int64_t * );
DBDLL_API db_result_t        db_check_position(db_cursor_t, db_flags_t, db_flags_t *);
#endif

DBDLL_API db_result_t        db_seek_first(db_cursor_t);
DBDLL_API db_result_t        db_seek_next(db_cursor_t);

DBDLL_API db_result_t        db_seek_prior(db_cursor_t);
DBDLL_API db_result_t        db_seek_last(db_cursor_t);
/** @} */

/** @addtogroup CAPITableCursor
 *  @{ */

DBDLL_API db_result_t        db_seek(db_cursor_t,
                                     db_seek_t,
                                     db_row_t,
                                     db_object_t,
                                     db_fieldno_t nfields);

#if DB_API_VER >= DB_API_111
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
#endif
/** @} */

/** @addtogroup CAPICursor
 *  @{ */
DBDLL_API db_result_t        db_fetch(db_cursor_t,
                                      db_row_t,
                                      db_object_t);
/** @} */

/** @addtogroup CAPITableCursor
 *  @{ */
DBDLL_API db_result_t        db_insert(db_cursor_t,
                                       db_row_t,
                                       db_object_t,
                                       db_flags_t);

DBDLL_API db_result_t        db_delete(db_cursor_t,
                                       db_flags_t);

DBDLL_API db_result_t        db_update(db_cursor_t,
                                       db_row_t,
                                       db_object_t);

#if DB_API_VER >= DB_API_106
DBDLL_API db_result_t        db_update_flags(db_cursor_t,
                                             db_row_t,
                                             db_object_t,
                                             db_flags_t);
#endif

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
#define DB_LOCK_MODE_MASK        0x00000003u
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
#define DB_INDEX_MASK            (DB_INDEX_MODE_MASK | DB_NUMBERED_INDEX | DB_CLUSTERING_INDEX)
#define DB_INDEX_MODE_MASK       0x30000000u
#endif
/** @} */

/** @name Insert Flags
 *  @{ */
/** @ingroup CAPITableCursor */
#ifndef _DB_OMIT_INSERT_FLAG_NAMES
/* insert flags */
/** Move the cursor position to the inserted record. */
#define DB_INSERT_SEEK_NEW       1u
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
#if DB_API_VER >= DB_API_103
#define DB_FIELD_NULL            DB_LEN_CONST(-1)
#else
#define DB_FIELD_NULL            DB_LEN_CONST(-2)
#endif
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
#if DB_API_VER >= DB_API_106
#define DB_BIND_LATE_BINDING     0x80000u

#define DB_BIND_MASK (DB_BIND_ABSOLUTE | DB_BIND_RELATIVE | DB_BIND_LATE_BINDING)
#else
#define DB_BIND_MASK (DB_BIND_ABSOLUTE | DB_BIND_RELATIVE)
#endif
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
#if DB_API_VER >= DB_API_111
#define DB_VARTYPE_BOOLEAN_TAG    (23)
#endif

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

#if DB_API_VER >= DB_API_111
/** Boolean data column. */
#define DB_VARTYPE_BOOLEAN        DB_VARTYPE_CONST(DB_VARTYPE_BOOLEAN_TAG)
#endif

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
