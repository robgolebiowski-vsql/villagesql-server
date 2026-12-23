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

#include "villagesql/schema/systable/pending_provisions.h"

#include <string>
#include <utility>

#include "sql/field.h"
#include "sql/table.h"
#include "villagesql/include/error.h"
#include "villagesql/schema/systable/helpers.h"

namespace villagesql {

namespace {

// Store the key columns, user (field 0) and host (field 1).
void store_key(TABLE &table, const PendingProvisionKey &key) {
  Field **field = table.field;
  field[0]->store(key.user().c_str(), key.user().length(),
                  &my_charset_utf8mb4_bin);
  field[1]->store(key.host().c_str(), key.host().length(),
                  &my_charset_utf8mb4_bin);
}

}  // namespace

bool TableTraits<PendingProvisionEntry>::read_from_table(
    TABLE &table, PendingProvisionEntry &entry) {
  Field **field = table.field;
  std::string user;
  std::string host;
  read_string_field(field[0], user);
  read_string_field(field[1], host);
  entry.set_key(PendingProvisionKey(std::move(user), std::move(host)));
  return false;
}

bool TableTraits<PendingProvisionEntry>::write_to_table(
    TABLE &table, const PendingProvisionEntry &entry) {
  store_key(table, entry.key());
  const int error = table.file->ha_write_row(table.record[0]);
  if (should_assert_if_true(error)) {
    LogVSQL(ERROR_LEVEL, "Failed to write pending provision for %s: error %d",
            entry.key().str().c_str(), error);
    return true;
  }
  return false;
}

bool TableTraits<PendingProvisionEntry>::delete_from_table(
    TABLE &table, const PendingProvisionEntry &entry) {
  store_key(table, entry.key());

  RowLookup row(table, 0);
  int error = row.read();
  if (error == HA_ERR_KEY_NOT_FOUND) return false;
  if (should_assert_if_true(error)) {
    LogVSQL(ERROR_LEVEL,
            "Failed to find pending provision for %s for delete: error %d",
            entry.key().str().c_str(), error);
    return true;
  }

  error = table.file->ha_delete_row(table.record[0]);
  if (should_assert_if_true(error)) {
    LogVSQL(ERROR_LEVEL, "Failed to delete pending provision for %s: error %d",
            entry.key().str().c_str(), error);
    return true;
  }
  return false;
}

}  // namespace villagesql
