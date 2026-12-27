#include <stdexcept>
#include <cppunit/extensions/HelperMacros.h>
#include "../vgm.h"

class VGM_Writer_Test : public CppUnit::TestFixture
{
	CPPUNIT_TEST_SUITE(VGM_Writer_Test);
	CPPUNIT_TEST(test_vgm_output);
	CPPUNIT_TEST(test_long_tags);
	CPPUNIT_TEST(test_no_loop);
	CPPUNIT_TEST(test_loop_from_start);
	CPPUNIT_TEST(test_loop_after_intro);
	CPPUNIT_TEST_SUITE_END();
public:
	void setUp()
	{
	}
	void tearDown()
	{
	}
	// VGM output will need to be verified manually as few asserts have been made on the output
	// right now we verify that allocations won't fail
	void test_vgm_output()
	{
		auto vgm = VGM_Writer("", 0x51, 0x80);
		vgm.poke32(0x2C, 7670454); // YM2612
		vgm.poke32(0x0C, 3579575); // SegaPSG
		vgm.poke16(0x28, 0x0009);
		vgm.poke8(0x2A, 0x10);
		vgm.poke8(0x2B, 0x03);
		vgm.write(0x50, 0, 0, 0x9f); // Mute PSG
		vgm.write(0x50, 0, 0, 0xbf);
		vgm.write(0x50, 0, 0, 0xdf);
		vgm.write(0x50, 0, 0, 0xff);
		vgm.write(0x52, 0, 0x2b, 0x80); // FM dac enable
		for(int i=0; i<1000000; i++)
		{
			// write a sawtooth waveform
			vgm.write(0x52, 0, 0x2a, (i & 0xff)); // FM dac data
			vgm.delay(1.5);
		}
		vgm.stop();
		vgm.write_tag();
		// verify sample count (1.5*1000000)
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1500000, vgm.peek32(0x18));
	}
	void test_long_tags()
	{
		std::string text(300, 'x');
		auto vgm = VGM_Writer("");
		while(vgm.get_position() < 99900)
			vgm.write(0x50, 0, 0, 0x9f);
		vgm.stop();
		vgm.write_tag({text, text, text, text, text, text, text, text, text, text, text});
		// 11 strings of 256 characters and a terminator
		uint32_t tag = 0x14 + vgm.peek32(0x14);
		CPPUNIT_ASSERT_EQUAL((uint32_t) 11 * 257 * 2, vgm.peek32(tag + 8));
		CPPUNIT_ASSERT_EQUAL(tag + 12 + 11 * 257 * 2, vgm.get_position());
		for(int i = 1; i <= 11; i++)
			CPPUNIT_ASSERT_EQUAL((uint16_t) 0, vgm.peek16(tag + 12 + i * 257 * 2 - 2));
	}
	void test_no_loop()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.write(0x50, 0, 0, 0x90);
		vgm.delay(1000);
		vgm.stop();
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0, vgm.peek32(0x1c));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0, vgm.peek32(0x20));
	}
	void test_loop_from_start()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.set_loop();
		vgm.write(0x50, 0, 0, 0x90);
		vgm.delay(1000);
		vgm.stop();
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0x80 - 0x1c, vgm.peek32(0x1c));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1000, vgm.peek32(0x20));
	}
	void test_loop_after_intro()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.write(0x50, 0, 0, 0x90);
		vgm.delay(300);
		vgm.set_loop();
		vgm.write(0x50, 0, 0, 0x9f);
		vgm.delay(1000);
		vgm.stop();
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1300, vgm.peek32(0x18));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1000, vgm.peek32(0x20));
	}
};

CPPUNIT_TEST_SUITE_REGISTRATION(VGM_Writer_Test);

