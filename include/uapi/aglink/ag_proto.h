/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2025-2026 Allwinner Technology Co., Ltd.
 */
/*
 * ag_proto.h - aglink transmit protocol define
 */

#ifndef __AG_LINK_PROTO_H__
#define __AG_LINK_PROTO_H__

#ifdef AGLINK_CHECKSUM
#define AGLINK_HDR_CKSUM
#endif
#ifdef AGLINK_HDR_CKSUM
#include "checksum.h"
#endif

#define TAG     "AW"
#define TAG_LEN sizeof(uint16_t)
#define CKSUM_LEN sizeof(uint16_t)

#define AGLINK_VERSION "1.0.1.1.4.2607201005"

#define MIN_FREE_SPACE (50*1024*1024) //50MB
#define CHIPID_STR_LEN  36
#define KEY_INFO_DEV "/sys/class/sunxi_info/key_info"
#define AW_LICENSE_PATH  "/mnt/UDISK/aw_LICENSE/aw_licecse.license"

struct aglink_hdr {
	uint16_t tag;
#ifdef AGLINK_HDR_CKSUM
	uint16_t checksum;
#endif
	uint8_t  type;
	uint8_t  ch;
	uint16_t seq;
	uint16_t len; /* payload len */
	uint8_t  payload[];
} __attribute__((packed));

#define XR_HDR_SZ sizeof(struct aglink_hdr)

enum AG_MODE {
	AG_MODE_PHOTO = 0,
	AG_MODE_VIDEO,
	AG_MODE_DOWNLOAD,
	AG_MODE_OTA,
	AG_MODE_AI,
	AG_MODE_NORMAL,
	AG_MODE_RECORD_AUDIO,
	AG_MODE_IDLE,
	AG_MODE_LIVESTREAM,
	AG_MODE_AOV,
	AG_MODE_VIDEO_VERTICAL,
	AG_MODE_VIDEO_PREVIEW,
	AG_MODE_AUDIO_PLAY,
	AG_MODE_MAX,
};

/* form TWS */
enum AG_AD_ID {
	AG_AD_TEST = 0,
	AG_AD_TIME,
	AG_AD_AP,
	AG_AD_P2P,
	AG_AD_STA,
	AG_AD_AUDIO,  //5
	AG_AD_OTA_START,
	AG_AD_VIDEO_STOP,
	AG_AD_RECORD_AUDIO_STOP,
	AG_AD_DELETE_MEDIA,
	AG_AD_TAKE_SG_PHOTO,  //10
	AG_AD_GET_SYS_VERSION,
	AG_AD_GET_CHIP_TEMP,
	AG_AD_GET_STROGE_CAPACITY,
	AG_AD_DOWNLOAD_STOP,
	AG_AD_GET_MEDIA_NUM,  //15
	AG_AD_SAVE_SYS_LOG,
	AG_AD_RT_MEDIA_STOP,
	AG_AD_P2P_RESTART,
	AG_AD_AUDIO_NAME,
	AG_AD_FACTORY_RESET,  //20
	AG_AD_AOV_STOP,
	AG_AD_GET_THUMB,
	AG_AD_AOV_VIDEO_SWAP,
	AG_AD_THERMAL_SET,
	AG_AD_GET_DEVICEID,		//25
	AG_AD_GET_SYSFILE_STATUS,
	AG_AD_WRITE_SYSFILE,
	AG_AD_WRITE_SYSFILE_END,
	AG_AD_CREATE_SYSFILE,
	AG_AD_VIDEO_START,  //30
	AG_AD_READ_FILE,
	AG_AD_READ_FILE_END,
	AG_AD_WRITE_FILE,
	AG_AD_WRITE_FILE_END,
	AG_AD_DOWNLOAD_FILE_END,  //35
	AG_AD_UPLOAD,
	AG_AD_SCAN_MP3,
	AG_AD_DELETE_MP3,
	AG_AD_CLOSE_WIFI,
	AG_AD_MP3_START,  //40
	AG_AD_UPLOAD_PAUSE,
	AG_AD_UPLOAD_RESUME,
	AG_AD_UPLOAD_CANCEL,
	AG_AD_AI_DETECT_ACK,	// ACK from host after receiving AG_VD_AI_DETECT (generic for face/plate etc.)
	AG_AD_DIS_LINE = 64,
	AG_AD_PAUSE,
	AG_AD_RESUME,
	AG_AD_RCVD_COMP,
};

/* form AW */
enum AG_VD_ID {
	AG_VD_TEST = 0,
	AG_VD_SYNC_1,
	AG_VD_SYNC_2,
	AG_VD_THUMB,
	AG_VD_THUMB_END,
	AG_VD_POWER_OFF,
	AG_VD_AP_SUCCESS,
	AG_VD_P2P_SUCCESS,
	AG_VD_VIDEO_START,
	AG_VD_VIDEO_END,
	AG_VD_STA_SUCCESS,
	AG_VD_STA_FAILED,
	AG_VD_OTA_SUCCESS,
	AG_VD_OTA_PG_BAR,
	AG_VD_OTA_FAILED,
	AG_VD_SDP,
	AG_VD_RECORD_AUDIO_START,
	AG_VD_SG_PHOTO_END,
	AG_VD_SYS_VERSION,
	AG_VD_CHIP_TEMP,
	AG_VD_STROGE_CAPACITY,
	AG_VD_GENERIC_RESPONSE,
	AG_VD_MEDIA_NUM,
	AG_VD_AOV_START,
	AG_VD_THERMAL_NOTIFY,
	AG_VD_SEND_DEVICEID,
	AG_VD_SEND_SYSFILE_MD5SUM,
	AG_VD_SEND_FILE,
	AG_VD_STA_DISCONN,
	AG_VD_AI_DETECT,
	AG_VD_AI_DETECT_END,
	AG_VD_MAX,
};

enum AG_GNR_CODE {
	AG_SUCCESS,                //Processed successfully
	AG_REJECTED,               //rejected this command
	AG_FAILED_NOMEMORY,        //no enough memory
	AG_FAILED_WRITE_FILE,      //write file failed
	AG_FAILED_READ_FILE,       //read file failed
	AG_FAILED_PROCESS,         //process failed
	AG_FAILED_NETWORK,         //Network access exception
	AG_FAILED_PARAMETER,       //Parameter error
	AG_DOWNLOAD_KEEPALIVE,     //keepalive
	AG_CONNECT_TIMEOUT,       //timeout
	AG_NETWORK_DISCONNECT,    //disconnect
	AG_LIVESTREAM_KEEPALIVE,   //livestream keepalive
	AG_LIVESTREAM_TIMEOUT,     //livestream timeout
	AG_LIVESTREAM_NOSTREAM,    //livestream no stream
	AG_FAILED_CAMERA_STATUS,   //VIN init fail
	AG_FAILED_DISK_FULL,      //Disk Full
	AG_FAILED_MOUNT_DISK,      //Mount UDISK
	AG_FAILED_LICENSE_VERIFY,    //license file Verify failed
	AG_LICENSE_NOT_FOUND,       //license file not found
	AG_AOV_STANDBY,            //AOV: send standby now
	AG_FAILED_UNKNOWN,         //unkown error
	AG_FAILED_WLAN_LOAD,       //wlan module load failed
	AG_FAILED_WLAN_TIMEOUT,    //wlan module load timeout
	AG_FAILED_WLAN_ALREADY,    //wlan module already loaded
	AG_UPLOAD_KEEPALIVE,       //upload keepalive
};

enum AG_UDISK_SPACE_STATUS {
	AG_UDISK_ENOUGH = 0,
	AG_UDISK_NOT_ENOUGH,
	AG_UDISK_FAILED,
};

enum AG_ENCODE_TYPE {
	AG_H264 = 0,
	AG_JPG,
	AG_H265,
};

enum AG_SPECIAL_MODE {
	AG_SPECIAL_NONE = 0,
	AG_SPECIAL_MULTI_FRAME_FUSION,
	AG_SPECIAL_LOW_MEM_PHOTO,
	AG_SPECIAL_AOV_AI_FACE,   // AOV face detection mode
	AG_SPECIAL_AOV_AI_PLATE,  // AOV plate detection mode
};

#define AG_ALIGNED 2

struct ag_generic_rsp {
	uint8_t mode;
	uint8_t code;
} __attribute__((packed, aligned(AG_ALIGNED)));

// TYPE: AG_AD_P2P
struct ag_wifi_p2p {
	uint8_t role;
	uint8_t name[32];
	uint8_t pwd[32];
} __attribute__((packed, aligned(AG_ALIGNED)));

// TYPE: AG_VD_P2P_SUCCESS
struct ag_wifi_p2p_success {
	uint8_t mac[6];
} __attribute__((packed, aligned(AG_ALIGNED)));

// TYPE: AG_AD_AP
struct ag_wifi_ap {
	uint8_t ssid[32];
	uint8_t pwd[32];
	uint8_t channel;
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_STA
struct ag_wifi_sta {
	uint8_t ssid[32];
	uint8_t pwd[32];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_TIME
struct ag_time {
	uint8_t mode;    // AG_MODE
	uint64_t timestamp;
	uint8_t timeout;    // FLOW_CTL_TIMEOUT
	uint16_t width;    //thumb width
	uint16_t height;    //thumb height
	uint16_t main_w;    //main width
	uint16_t main_h;    //mian height
	uint8_t fps;
	uint8_t encodetype; //0:H264; 1:JPG; 2:H265
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_AUDIO
struct ag_audio {
	uint8_t data[1024];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_AUDIO_NAME
struct ag_audio_name {
	uint8_t state;
	uint8_t data[24];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_OTA_START
struct ag_ota_start {
	uint8_t url[128];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_DELETE_MEDIA
enum del_media {
	DM_SINGLE = 0,
	DM_ALL = 1
};

struct ag_del_media {
	uint8_t type;
	uint8_t name[24];
} __attribute__((packed, aligned(AG_ALIGNED)));
//TYPE: AG_VD_SYNC_1/2
struct ag_sync {
	uint8_t mode;
	uint8_t str[5];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: COMMON CODE,eg error code.
struct ag_common {
	uint8_t code;
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_PHOTO_COUNT
struct ag_photo_count {
	uint32_t jpg_count;
	uint32_t mp4_count;
	uint32_t audio_count;
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_VD_SYNC_1/2
struct ag_ota_bar {
	uint8_t download_schedule;
	uint8_t write_data_schedule;
} __attribute__((packed, aligned(AG_ALIGNED)));

//transport protocol
enum AG_NET_PROTOCOL {
	AG_PROTO_HTTP = 0,
	AG_PROTO_HTTPS,
	AG_PROTO_WEBSOCKET,
	AG_PROTO_WEBRTC,
	AG_PROTO_RTSP,
	AG_PROTO_TCP,
};
//TYPE: AG_VD_SDP
struct ag_sdp {
	uint8_t ip[4];
	uint32_t port;
	uint8_t path[32];
	uint8_t protocol; //AG_NET_PROTOCOL
} __attribute__((packed, aligned(AG_ALIGNED)));

enum ag_bootmedium {
	AG_BOOT_NOR = 0,
	AG_BOOT_SDNAND,
	AG_BOOT_UNKNOW,
};

enum ag_version_verify {
	AG_VERSION_IDENTICAL = 0,   //The sdnand version is the identical as the nor version.
	AG_VERSION_DIFFERENT,           //The sdnand version is the different as the nor version.
	AG_VERSION_NONEED,                      //Currently in sdnand media, no need to read.
	AG_VERSION_UNKNOW,                      //An error occurred while reading sdnand version information.
};

enum ag_get_file_status {
	AG_GET_FILE_MD5SUM = 0,   //Get the MD5 value of the file.
	AG_GET_LICENCEFILE_VERIFY,           //Verify the license file.
};

//TYPE:AG_VD_SYS_VERSION
struct ag_sys_version {
	uint8_t version[24];
	uint8_t bootmedium;
	uint8_t nor_partition_num;
	uint8_t sdnand_partition_num;
	uint8_t version_verify;
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE:AW_VD_CHIP_TEMP
struct ag_chip_temp {
	int temp;
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE:AG_VD_STROGE_CAPACITY
struct ag_stroge_capacity {
	uint64_t used;
	uint64_t free;
} __attribute__((packed, aligned(AG_ALIGNED)));

struct ag_deviceid {
	uint8_t chid_buffer[CHIPID_STR_LEN];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_THERMAL_SET
struct ag_thermal_set {
	uint8_t enable;     // 0: disable, 1: enable thermal management
	uint8_t temperature; // temperature threshold in Celsius
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_VD_THERMAL_NOTIFY
struct ag_thermal_notify {
	uint8_t temperature; // current temperature in Celsius
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_VD_THERMAL_NOTIFY
struct ag_read_file {
	uint8_t name[128]; // current temperature in Celsius
	uint32_t len;
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_GET_SYSFILE_STATUS
struct ag_sysfile_status {
	uint8_t type;
	uint8_t path[64];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_AD_CREATE_SYSFILE
struct ag_create_sysfile {
	uint8_t state;
	uint8_t path[64];
} __attribute__((packed, aligned(AG_ALIGNED)));

//TYPE: AG_VD_SEND_SYSFILE_MD5SUM
struct ag_send_md5sum {
	uint8_t md5sum[16];
} __attribute__((packed, aligned(AG_ALIGNED)));

/* ===== AI Detection Result Structures ===== */

enum AG_AI_DETECT_TYPE {
	AG_AI_DETECT_FACE   = (1 << 0),  // face detection
	AG_AI_DETECT_PLATE  = (1 << 1),  // plate recognition
	AG_AI_DETECT_QRCODE = (1 << 2),  // QR code recognition
	AG_AI_DETECT_PET    = (1 << 3),  // pet detection
};

enum AG_AI_OUTPUT_FLAG {
	AG_AI_OUTPUT_VECTOR = (1 << 0),  // contains feature vector
	AG_AI_OUTPUT_CROP   = (1 << 1),  // contains cropped JPEG
	AG_AI_OUTPUT_TEXT   = (1 << 2),  // contains text result
};

#define AG_AI_FACE_VECTOR_DIM   128
#define AG_AI_FACE_VECTOR_SIZE  (AG_AI_FACE_VECTOR_DIM * sizeof(float))        // 512
#define AG_AI_VECTOR_ID_SZ      sizeof(uint32_t)                               // 4
// Vector item layout: [float[128] 512B][uint32_t object_id 4B] = 516B
// float start offset is always a multiple of 4, naturally aligned, accessible via float* directly.
#define AG_AI_VECTOR_ITEM_SIZE  (AG_AI_FACE_VECTOR_SIZE + AG_AI_VECTOR_ID_SZ)  // 516

//TYPE: AG_VD_AI_DETECT
// Single-frame total length (AG_AI_DETECT_SZ + data_len) must not exceed 65535 bytes -- limited by
// the uint16_t len param of aglink_tx_data(); larger payloads need upper-layer framing.
struct ag_ai_detect {
	uint8_t  detect_types;    // AG_AI_DETECT_TYPE bitmask
	uint8_t  output_flags;    // AG_AI_OUTPUT_FLAG bitmask
	uint16_t vector_count;    // number of feature vectors in data
	uint16_t crop_count;      // number of cropped images in data
	uint16_t text_count;      // number of text strings in data
	uint16_t data_len;        // length of following data in bytes
	uint8_t  data[];          // C99 flexible array member, data_len bytes follow
} __attribute__((packed, aligned(AG_ALIGNED)));

#define AG_AI_DETECT_SZ  sizeof(struct ag_ai_detect)   // = 10
#endif
