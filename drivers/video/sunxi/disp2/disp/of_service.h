/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef __OF_SERVICE_H__
#define __OF_SERVICE_H__

#define NAME_LENGTH 32

struct device_node *get_node_by_name(char *main_name);
struct property *get_property_by_name(struct device_node *node,
		char *property_name, int *command_property_length);
struct property *get_property_by_index(struct device_node *node, char *config_start, int index);
int insert_property(struct device_node *node, struct property **new_pp, char *reference_name, int index);
int delete_property(struct device_node *np, struct property *prop);

#endif
