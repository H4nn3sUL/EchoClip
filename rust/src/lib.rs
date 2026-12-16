use jni::objects::{JClass, JShortArray};
use jni::sys::{jbyteArray, jint};
use jni::JNIEnv;
use once_cell::sync::Lazy;
use parking_lot::Mutex;
use std::collections::VecDeque;
use mp3lame_encoder::{Bitrate, Builder, FlushNoGap, MonoPcm, Quality};

const RATE: u32 = 16_000;
const CAPACITY: usize = RATE as usize * 60;
static PCM: Lazy<Mutex<VecDeque<i16>>> = Lazy::new(|| Mutex::new(VecDeque::with_capacity(CAPACITY)));

#[no_mangle]
pub extern "system" fn Java_com_echoclip_app_NativeBridge_nativePush(env: JNIEnv, _class: JClass, data: JShortArray) {
    let Ok(length) = env.get_array_length(&data) else { return };
    let mut values = vec![0i16; length as usize];
    if env.get_short_array_region(&data, 0, &mut values).is_err() { return; }
    let mut ring = PCM.lock();
    for sample in values { if ring.len() == CAPACITY { ring.pop_front(); } ring.push_back(sample); }
}

#[no_mangle]
pub extern "system" fn Java_com_echoclip_app_NativeBridge_nativeClear(_env: JNIEnv, _class: JClass) { PCM.lock().clear(); }

#[no_mangle]
pub extern "system" fn Java_com_echoclip_app_NativeBridge_nativeExport(env: JNIEnv, _class: JClass, seconds: jint) -> jbyteArray {
    let seconds = if [15, 30, 60].contains(&seconds) { seconds as usize } else { return std::ptr::null_mut() };
    let ring = PCM.lock();
    let count = ring.len().min(seconds * RATE as usize);
    if count == 0 { return std::ptr::null_mut(); }
    let pcm: Vec<i16> = ring.iter().skip(ring.len() - count).copied().collect();
    drop(ring);
    let Some(builder) = Builder::new() else { return std::ptr::null_mut() };
    let Ok(builder) = builder.with_num_channels(1) else { return std::ptr::null_mut() };
    let Ok(builder) = builder.with_sample_rate(RATE) else { return std::ptr::null_mut() };
    let Ok(builder) = builder.with_brate(Bitrate::Kbps64) else { return std::ptr::null_mut() };
    let Ok(builder) = builder.with_quality(Quality::Good) else { return std::ptr::null_mut() };
    let Ok(mut encoder) = builder.build() else { return std::ptr::null_mut() };
    let mut mp3 = Vec::with_capacity(mp3lame_encoder::max_required_buffer_size(pcm.len()));
    if encoder.encode_to_vec(MonoPcm(&pcm), &mut mp3).is_err() { return std::ptr::null_mut(); }
    if encoder.flush_to_vec::<FlushNoGap>(&mut mp3).is_err() { return std::ptr::null_mut(); }
    env.byte_array_from_slice(&mp3).map_or(std::ptr::null_mut(), |a| a.into_raw())
}
