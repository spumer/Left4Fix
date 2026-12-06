/**
 * vim: set ts=4 :
 * =============================================================================
 * Left 4 Fix SourceMod Extension
 * Copyright (C) 2014 Spumer.
 * =============================================================================
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License, version 3.0, as published by the
 * Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * As a special exception, AlliedModders LLC gives you permission to link the
 * code of this program (as well as its derivative works) to "Half-Life 2," the
 * "Source Engine," the "SourcePawn JIT," and any Game MODs that run on software
 * by the Valve Corporation.  You must obey the GNU General Public License in
 * all respects for all other code used.  Additionally, AlliedModders LLC grants
 * this exception to all derivative works.  AlliedModders LLC defines further
 * exceptions, found in LICENSE.txt (as of this writing, version JULY-31-2007),
 * or <http://www.sourcemod.net/license.php>.
 *
 * Version: $Id$
 */

#include <asm/asm.h>
#include "versus_round_gate.h"
#include "extension.h"
#include "CDetour/detourhelpers.h"

/*
 * CDirectorVersusMode::OnRoundStartNonVirtual arms the whole versus round state
 * (m_bVersusRoundInProgress, marker counter/limit, marker timer) only when
 * HasPlayerControlledZombies() is true at the round-start frame. A round that
 * starts with no human on the infected team is never re-checked and stays
 * unarmed forever: score recompute is gated off for the whole round, so the
 * TAB score, the L4FIX natives and versus_marker_reached all stay dead, and
 * EndVersusModeRound skips the round result. NOP-ing the gate's JZ makes the
 * engine arm every versus round exactly like a healthy one.
 *
 * Layout at the signature (linux server_srv.so, builds 2243 and 10097):
 *   +0  55 89 E5 57 56 53 83 EC 2C 8B 7D 08   prologue
 *   +12 E8 xx xx xx xx                        CALL HasPlayerControlledZombies
 *   +17 84 C0                                 TEST AL, AL
 *   +19 0F 84 xx xx xx xx                     JZ <function end>  <- patch: 6x NOP
 */
#define GATE_JZ_OFFSET 19
#define GATE_JZ_LEN 6

void VersusRoundGate::Patch() {
	if(m_isPatched) return;

	if( !g_pGameConf->GetMemSig("OnRoundStartNonVirtual_Gate", (void **)&m_regionAddr) || !m_regionAddr ) {
		g_pSM->LogError(myself, "VersusRoundGate -- Could not find 'OnRoundStartNonVirtual_Gate' signature");
		return;
	}

	uint8_t *jz = (uint8_t *)m_regionAddr + GATE_JZ_OFFSET;
	if( jz[-2] != 0x84 || jz[-1] != 0xC0 || jz[0] != 0x0F || jz[1] != 0x84 ) {
		g_pSM->LogError(myself, "VersusRoundGate -- unexpected bytes at the gate (signature drift?), patch NOT applied");
		return;
	}

	m_regionLen = GATE_JZ_LEN;
	ISourcePawnEngine *sengine = g_pSM->GetScriptingEngine();
	m_regionData = (uint8_t *)sengine->AllocatePageMemory(m_regionLen);
	copy_bytes(jz, m_regionData, m_regionLen);

	SetMemPatchable(jz, m_regionLen);
	fill_nop(jz, m_regionLen);

	m_isPatched = true;
	L4D_DEBUG_LOG("VersusRoundGate patched: every versus round will be armed at round start");
}

void VersusRoundGate::Unpatch() {
	if(!m_isPatched) return;

	if(m_regionData) {
		ISourcePawnEngine *sengine = g_pSM->GetScriptingEngine();
		copy_bytes(m_regionData, (uint8_t *)m_regionAddr + GATE_JZ_OFFSET, m_regionLen);
		sengine->FreePageMemory(m_regionData);
		m_regionData = nullptr;
	}

	m_isPatched = false;
}
