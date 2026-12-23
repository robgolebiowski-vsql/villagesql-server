/* Copyright (c) 2026 VillageSQL Contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <https://www.gnu.org/licenses/>.
 */

#ifndef VILLAGESQL_SCHEMA_SYSTABLE_PENDING_PROVISIONS_H_
#define VILLAGESQL_SCHEMA_SYSTABLE_PENDING_PROVISIONS_H_

#include <cassert>
#include <string>

#include "villagesql/schema/identifier_names.h"
#include "villagesql/schema/systable/helpers.h"

struct TABLE;

namespace villagesql {

template <typename EntryType>
struct TableTraits;

// Key for pending_provisions entries: the account `user`@`host`.
// The user name compares exactly and the host name case-insensitively, as
// MySQL compares account names.
struct PendingProvisionKey {
 public:
  PendingProvisionKey() = default;

  PendingProvisionKey(std::string user, std::string host)
      : user_(std::move(user)),
        host_(std::move(host)),
        normalized_key_(
            join_key_components({canonical_account_user_name(user_),
                                 canonical_account_host_name(host_)})) {}

  const std::string &str() const { return normalized_key_; }

  const std::string &user() const { return user_; }
  const std::string &host() const { return host_; }

  bool operator<(const PendingProvisionKey &other) const {
    return normalized_key_ < other.normalized_key_;
  }
  bool operator==(const PendingProvisionKey &other) const {
    return normalized_key_ == other.normalized_key_;
  }

 private:
  std::string user_;
  std::string host_;
  std::string normalized_key_;
};

// Entry for the pending_provisions system table. A row says that a VEF auth
// login started provisioning the account and has not finished: it is written
// before the CREATE USER and deleted after the last GRANT. A row that outlives
// its login, because the server crashed in between, makes the account's next
// login finish the provisioning.
struct PendingProvisionEntry {
 public:
  using key_type = PendingProvisionKey;

  explicit PendingProvisionEntry(PendingProvisionKey key)
      : key_(std::move(key)) {}

  PendingProvisionEntry() = default;

  const PendingProvisionKey &key() const { return key_; }

  const std::string &user() const { return key_.user(); }
  const std::string &host() const { return key_.host(); }

 protected:
  void set_key(PendingProvisionKey key) { key_ = std::move(key); }
  friend struct TableTraits<PendingProvisionEntry>;

 private:
  PendingProvisionKey key_;
};

template <>
struct TableTraits<PendingProvisionEntry> {
  // Read a row of villagesql.pending_provisions into `entry`. Returns false
  // on success, true on error.
  static bool read_from_table(TABLE &table, PendingProvisionEntry &entry);

  // Insert `entry` as a row. The record must be prepared for the write.
  // Returns false on success, true on error.
  static bool write_to_table(TABLE &table, const PendingProvisionEntry &entry);

  // A row has no fields besides its key, so it is never updated.
  static bool update_in_table(TABLE & /*table*/,
                              const PendingProvisionEntry & /*entry*/,
                              const PendingProvisionKey & /*old_key*/) {
    assert(VILLAGESQL_NOT_IMPLEMENTED);
    return true;
  }

  // Delete the row of `entry`. A missing row is not an error. Returns false
  // on success, true on error.
  static bool delete_from_table(TABLE &table,
                                const PendingProvisionEntry &entry);
};

}  // namespace villagesql

#endif  // VILLAGESQL_SCHEMA_SYSTABLE_PENDING_PROVISIONS_H_
