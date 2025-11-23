/**
 * Copyright (c) 2025, Scitix Tech PTE. LTD. All rights reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include <string.h>

#include "logger.h"
#include "ucommd.h"

namespace ucommd {

bool isDualRailCluster() {
  static char* legacy_cluster_env{nullptr};
  if (!legacy_cluster_env) legacy_cluster_env = getenv("NCCL_IB_LEGACY_CLUSTER");
  if ( legacy_cluster_env != nullptr && legacy_cluster_env[0] > '0') return true;

  static const char* dual_rail_clusters_[] = {
    "draco",
  };

  static char hostname_[256] = {0};
  if (!hostname_[0]) {
    const char* node_name_env = getenv("NODE_NAME");
    if (node_name_env && node_name_env[0]) {
      strncpy(hostname_, node_name_env, 64);
    } else {
      if (-1 == gethostname(hostname_, sizeof(hostname_))) {
        strncpy(hostname_, "unknown", 16);
        return false;
      }
    }
  }
  for (size_t i = 0; i < sizeof(dual_rail_clusters_) / sizeof(dual_rail_clusters_[0]); i++) {
    if (strncmp(dual_rail_clusters_[i], hostname_, strlen(dual_rail_clusters_[i])) == 0) {
      return true;
    }
  }
  return false;
}

bool isGpfsRail(char* dev_name, int port_num) {
  static const char* subnet_prefix_ = "fe80:0000:0000:0000";
  char gid_path[PATH_MAX] = {0};
  snprintf(gid_path, PATH_MAX, "/sys/class/infiniband/%s/ports/%d/gids/0", dev_name, port_num);
  int fd = open(gid_path, O_RDONLY);
  if (fd == -1) {
    LogWarn("ucommd: unable to open gid file %s, errno=%d", gid_path, errno);
    return false;
  }
  char gid_prefix[40] = {0};
  int ret = read(fd, gid_prefix, strlen(subnet_prefix_));
  close(fd);
  if (ret == -1) {
    LogWarn("ucommd: unable to get gid prefix, errno=%d", errno);
    return false;
  }
  if (strncmp(gid_prefix, subnet_prefix_, strlen(subnet_prefix_))) {
    return false;
  }
  return true;
}

} // namespace ucommd
