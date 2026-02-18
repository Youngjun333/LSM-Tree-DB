/**
 * engine.cpp — Minimal engine API stubs for scaffold builds.
 */
#include "engine.h"

#include <cstdlib>

lsm_status_t lsm_engine_t::open(const lsm_options_t *opts)
{
    (void)opts;
    if (opened_) {
        (void)close();
    }
    opened_ = false;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::close()
{
    if (!opened_) return LSM_OK;
    opened_ = false;
    return LSM_OK;
}

lsm_status_t lsm_engine_t::put(const lsm_slice_t *key, const lsm_slice_t *value)
{
    (void)key;
    (void)value;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::get(const lsm_slice_t *key, std::uint8_t **value_out, std::size_t *value_len_out)
{
    (void)key;
    if (value_out) *value_out = nullptr;
    if (value_len_out) *value_len_out = 0;
    return LSM_ERR_NOT_FOUND;
}

lsm_status_t lsm_engine_t::del(const lsm_slice_t *key)
{
    (void)key;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::txn_begin(lsm_txn_t *txn, bool read_only)
{
    if (!txn) return LSM_ERR_INVALID;
    txn->txn_id = 0;
    txn->read_seq = 0;
    txn->write_seq = 0;
    txn->read_only = read_only;
    txn->committed = false;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::txn_put(lsm_txn_t *txn, const lsm_slice_t *key, const lsm_slice_t *value)
{
    (void)txn;
    (void)key;
    (void)value;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::txn_get(lsm_txn_t *txn, const lsm_slice_t *key,
                                   std::uint8_t **value_out, std::size_t *value_len_out)
{
    (void)txn;
    (void)key;
    if (value_out) *value_out = nullptr;
    if (value_len_out) *value_len_out = 0;
    return LSM_ERR_NOT_FOUND;
}

lsm_status_t lsm_engine_t::txn_delete(lsm_txn_t *txn, const lsm_slice_t *key)
{
    (void)txn;
    (void)key;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::txn_commit(lsm_txn_t *txn)
{
    (void)txn;
    return LSM_ERR_IO;
}

lsm_status_t lsm_engine_t::txn_abort(lsm_txn_t *txn)
{
    (void)txn;
    return LSM_OK;
}
