/*
	File:		GCDevicesPane.h

	Contains:	Pane for manipulating file devices.

	Derived from Apple's Appearance SDK

	$Log$
*/

#pragma once

#include "GCPane.h"

class GCDevicesPane : public GCPane
{
public:
		GCDevicesPane( DialogPtr dialog, SInt16 items );
	virtual ~GCDevicesPane();
	
	virtual void	ItemHit( SInt16 item );
};
