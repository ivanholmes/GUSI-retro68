/*
	File:		GCPane.cp

	Contains:	Base class for panes in our GCDialog.

	Derived from Apple's Appearance SDK

	$Log$
*/

#include "GCPane.h"

GCPane::GCPane( DialogPtr dialog, SInt16 items )
{
	fDialog = dialog;
	fOrigItems = items;
}

GCPane::~GCPane()
{
}

void
GCPane::ItemHit( SInt16 )
{
}

void
GCPane::Idle()
{
}
