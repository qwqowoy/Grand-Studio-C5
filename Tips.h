#pragma once
inline String helpFor(int i,bool en){
 static constexpr const char* descriptions[][2]={
 {"提高會削弱琴音高頻，適合柔和伴奏。","Reduce upper frequencies for a gentler accompaniment."},
 {"提高最初 20 ms 的敲擊音量，適合節奏型。","Boost the first 20 ms for rhythmic playing."},
 {"提高前 100 ms 音量，讓旋律更突出。","Emphasise the first 100 ms to bring out a melody."},
 {"延長淡入會柔化起音，快奏宜短。","Lengthen fade-in to soften the attack. Keep short for fast runs."},
 {"正值選較強採樣層，不直接提高 MIDI 力度。","Choose a harder sample layer without changing note velocity."},
 {"提高會拉大弱奏與強奏的音量差。","Increase loudness contrast for expressive passages."},
 {"正值使強奏更亮，厚和弦宜少量。","Brighten loud notes. Use sparingly for dense chords."},
 {"提高使輕觸時的高頻更柔和。","Soften the top end of quiet notes for ballads."},
 {"舊版力度指數已改用圖形曲線。","Legacy exponent. Use the velocity graph."},
 {"提高可避免弱奏過輕，會縮小動態。","Lift quiet notes in a band mix at the cost of dynamics."},
 {"降低可避免觸發最強層，須高於最低力度。","Lower to avoid the hardest layers. Keep above the minimum."},
 {"正值提高輕觸輸出，適合偏重的鍵盤。","Lift soft touches on heavy keyboards."},
 {"正值提高重觸輸出，較易達最大力度。","Raise hard touches to reach loud layers more easily."},
 {"整體平移力度，極端設定會壓縮可用範圍。","Shift velocity globally. Extreme offsets narrow the range."},
 {"降低會加速消散，100% 保留錄音自然尾音。","Shorten sustain for clarity. 100% keeps natural tails."},
 {"提高加速 MIDI 48 以下琴音衰減，減少低音堆積。","Shorten notes below MIDI 48 to clear bass buildup."},
 {"提高加速 MIDI 48–71 琴音衰減，改善伴奏分離度。","Shorten MIDI 48–71 to separate accompaniment notes."},
 {"提高加速 MIDI 72 以上琴音衰減，減少高音重疊。","Shorten MIDI 72 and above for cleaner treble runs."},
 {"正值升高整體音高，合奏時用於校音。","Raise overall pitch to tune with an ensemble."},
 {"正值降低低音並提高高音，合奏時避免過度伸展。","Lower bass and raise treble. Use subtle stretch for ensemble work."},
 {"提高放鍵後的衰減時間，實際長度依原始分區。","Extend key-up tails. Duration depends on the sample region."},
 {"提高加快未踩踏板時的制音，適合斷奏。","Damp released strings faster for staccato."},
 {"提高琴鍵放開的機械聲，近距聆聽宜少量。","Raise recorded key noise. Keep subtle for close listening."},
 {"提高踏板到達端點時的錄音音量。","Raise pedal recordings at full travel for more mechanical detail."},
 {"提高原始放鍵諧波尾音，並非額外合成共鳴。","Raise recorded harmonic releases for richer tails."},
 {"增減 105 Hz 附近厚度，低音過重時降低。","Adjust weight near 105 Hz. Cut for boomy bass."},
 {"增減 580 Hz 附近中頻，伴奏混濁時降低。","Shape 580 Hz body. Cut to clear muddy accompaniment."},
 {"增減 4.9 kHz 附近清晰度，強奏過刺時降低。","Adjust clarity near 4.9 kHz. Cut for harsh forte."},
 {"調整 2.5 kHz 高架增益，增加可凸顯旋律。","Adjust the 2.5 kHz high shelf for melodic presence."},
 {"增減 330 Hz 附近溫暖感，避免中低頻過量。","Shape warmth near 330 Hz. Avoid excessive low mids."},
 {"增減 7.9 kHz 附近光澤，耳機演奏宜適量。","Shape shimmer near 7.9 kHz. Use gently on headphones."},
 {"提高 13.9 kHz 高架增益，亦可能突顯錄音底噪。","Lift the 13.9 kHz air shelf. Noise may become audible."},
 {"調整起音前 20 ms 的高頻，增強快速音符輪廓。","Shape attack highs over 20 ms to articulate fast notes."},
 {"放大左右差異，0% 為單聲道。舞台請檢查單聲道。","Scale the stereo difference. Check stage mono at 0%."},
 {"正值衰減左側，負值衰減右側，用於定位。","Positive attenuates left, negative attenuates right for placement."},
 {"選擇等化中心，增益為零時不生效。","Tune the EQ centre. Set nonzero gain to hear it."},
 {"提高或削減中心頻率，提升時留意峰值。","Boost or cut the selected band. Watch peak headroom."},
 {"提高會收窄作用頻帶，適合修正局部共振。","Narrow the EQ band to target a local resonance."},
 {"提高可去除低頻震動，零為關閉。","Raise to remove rumble. Zero disables the filter."},
 {"降低使音色變暗，20 kHz 為關閉。","Lower for a darker mix. 20 kHz disables the filter."},
 {"提高早期反射，增強近牆空間感。","Add early reflections to suggest nearby surfaces."},
 {"延後濕聲進入，讓琴槌瞬態更清楚。","Delay the wet onset to separate hammer transients."},
 {"增加回授尾音時間，快奏宜短，吸音會影響實際長度。","Extend feedback decay for slow pieces. Damping affects duration."},
 {"提高會加速殘響高頻衰減，減少尖銳感。","Darken high-frequency tails to reduce harshness."},
 {"增加濕聲比例並減少乾聲，過高會模糊起音。","Add wet sound and reduce dry level. Too much masks attacks."},
 {"調整最終電平。強奏前請預留數位餘裕。","Set final level. Leave headroom for fortissimo."},
 {"啟用瞬時峰值保護。若頻繁介入請降低主音量。","Enable a peak ceiling. Lower master if it engages frequently."},
 {"增加可同時播放的聲部數。低延遲時注意負載。","Allow more voices. Check CPU at low latency."},
 {"提高會延長反射路徑，適合寬廣空間。","Lengthen reflection paths for a more spacious hall."},
 {"提高全通擴散強度，令反射更密集。","Increase all-pass diffusion for denser reflections."},
 {"提高可減少低音進入混響，改善伴奏清晰度。","Keep bass out of the wet signal for clearer accompaniment."},
 {"降低可減少殘響高頻，乾聲不變。","Lower for a darker tail without filtering the dry piano."},
 {"調整混響左右差異，過寬時請檢查單聲道。","Scale wet stereo difference. Check mono at high settings."},
 {"提高延遲調變幅度，過大會有音高漂移感。","Increase delay modulation. Excess depth can sound detuned."},
 {"提高調變速度，抒情曲宜緩慢。","Speed up modulation. Keep slow for ballads."},
 {"開啟會淡出濕聲，便於直接比較乾聲。","Fade out the wet signal for direct dry comparison."}
 };
 static_assert(std::size(descriptions)==N);
 return String::fromUTF8(descriptions[i][en?1:0]);
}
struct FineSlider:Slider{
 bool fine=false;double initial=0;
 void mouseDown(const MouseEvent& e)override{
  fine=e.mods.isShiftDown()&&e.getNumberOfClicks()==1;
  if(!fine){Slider::mouseDown(e);return;}
  initial=getValue();if(onDragStart)onDragStart();
 }
 void mouseDrag(const MouseEvent& e)override{
  if(!fine){Slider::mouseDrag(e);return;}
  setValue(initial+(e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())*(getMaximum()-getMinimum())/2200.,sendNotificationSync);
 }
 void mouseUp(const MouseEvent& e)override{
  if(fine){fine=false;if(onDragEnd)onDragEnd();}else Slider::mouseUp(e);
 }
};
