// DANA-doom addition to jWadUtil (https://github.com/FrenkelS/jWadUtil): our own file,
// GPLv3 or later like the rest of DANA-doom. See tools/README.md.
package com.sfprod.jwadutil.dana;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.List;

import com.sfprod.jwadutil.Lump;
import com.sfprod.jwadutil.WadFile;
import com.sfprod.jwadutil.WadProcessor4Colors;
import com.sfprod.utils.ByteBufferUtils;

/**
 * AlphaSmart Dana: 2 bpp LCD, 4 grays, 0 = white and 3 = black, most significant pixel first.
 * Sound effects stay as raw unsigned 8-bit samples at 11025 Hz (played through PWM1).
 */
public class WadProcessor4ColorsDana extends WadProcessor4Colors {

	public WadProcessor4ColorsDana(String title, ByteOrder byteOrder, WadFile wadFile) {
		super(title, byteOrder, wadFile, true, true);
	}

	@Override
	protected void processSoundEffects() {
		wadFile.removeLumps("DP"); // PC speaker sound effects

		List<Lump> lumps = wadFile.getLumpsByName("DS");
		lumps.stream().map(this::processSoundEffect).forEach(wadFile::replaceLump);
	}

	private Lump processSoundEffect(Lump lump) {
		ByteBuffer data = lump.dataAsByteBuffer();
		data.getShort(); // format number (3)
		data.getShort(); // sample rate (11025)
		int length = data.getInt() - 32; // samples + 32 pad bytes
		data.get(new byte[16]);
		byte[] buffer = new byte[length];
		data.get(buffer);
		return new Lump(lump.name(), buffer, ByteBufferUtils.DONT_CARE);
	}
}
