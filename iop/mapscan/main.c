/* Offline directory enumeration only. No USB drivers or network dependency. */
#include <loadcore.h>
#include <ioman.h>
#include <iox_stat.h>
#include <sifcmd.h>
#include <thbase.h>
#include <sysclib.h>
#include "mapscan.h"

IRX_ID("dl_mapscan", 2, 1);
static SifRpcDataQueue_t queue;
static SifRpcServerData_t server;
static int request[16] __attribute__((aligned(64)));
static mapScanReply_t reply __attribute__((aligned(64)));
static int directory = -1;
static mapDirectorySource_e source;

/* USB writes an extended stat before the filename. Keep the full record
 * off the RPC thread stack even when the selected filesystem is HostFS. */
static union {
	io_dirent_t host;
	iox_dirent_t usb;
} entry;

static void* dispatch(int command, void* data, int size)
{
	int n;
	int preferUsb = data && size >= (int)sizeof(int) && *(int*)data == MAP_SOURCE_USB;
	memset(&reply, 0, sizeof(reply));
	if (command == MAP_DIRECTORY_OPEN || command == MAP_DIRECTORY_CLOSE) {
		if (directory >= 0)
			dclose(directory);
		directory = -1;
		if (command == MAP_DIRECTORY_OPEN) {
			directory = preferUsb ? -1 : dopen("host0:dl", 0);
			source = MAP_SOURCE_HOST;
			if (directory < 0) {
				directory = dopen("mass:/dl", 0);
				source = MAP_SOURCE_USB;
			}
			reply.source = directory < 0 ? MAP_SOURCE_DEFAULT : source;
			reply.status = directory < 0 ? directory : 1;
		}
	} else if (command == MAP_DIRECTORY_NEXT && directory >= 0) {
		memset(&entry, 0, sizeof(entry));
		reply.status = dread(directory, &entry.host);
		if (reply.status > 0) {
			const char* name = source == MAP_SOURCE_USB ? entry.usb.name : entry.host.name;
			for (n = 0; n < sizeof(reply.name) - 1 && name[n]; ++n)
				reply.name[n] = name[n];
			/* Long filenames cannot fit our map ABI; ignore them safely. */
			if (name[n])
				reply.name[0] = 0;
		}
	} else
		reply.status = -1;
	return &reply;
}

static void serve(void* arg)
{
	(void)arg;
	SifSetRpcQueue(&queue, GetThreadId());
	SifRegisterRpc(&server, MAP_DIRECTORY_SERVICE, dispatch, request, 0, 0, &queue);
	SifRpcLoop(&queue);
}

int _start(int argc, char** argv)
{
	iop_thread_t thread;
	int id;
	(void)argc;
	(void)argv;
	memset(&thread, 0, sizeof(thread));
	thread.attr = TH_C;
	thread.thread = serve;
	thread.priority = 0x68;
	thread.stacksize = 0x1000;
	SifInitRpc(0);
	id = CreateThread(&thread);
	if (id < 0)
		return MODULE_NO_RESIDENT_END;
	if (StartThread(id, 0) < 0) {
		DeleteThread(id);
		return MODULE_NO_RESIDENT_END;
	}
	return MODULE_RESIDENT_END;
}
