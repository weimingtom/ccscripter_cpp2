//
//  TYSoundController.h
//  Tukuyomi
//
//  Created by toveta on Sun Oct 07 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once //TY_TYSOUNDCONTROLLER_H

#include <string>
#include <foundation/Foundation.h>

inline constexpr int TYSOUND_VOLUME_MAX = 256;



// 効果音を扱うクラス。
class TYSoundController : public Object {
protected:
    Ptr<AudioPlayer> playSound;
    std::string soundPath;
    bool isLoop = false;
    bool postingNotification = false;


public:
//+(void)setPostingNotification:(BOOL)aBool;

    explicit TYSoundController(const std::string& path, bool aBool, int volume = TYSOUND_VOLUME_MAX);
//-(void)setSound:(NSString*)soundPath loop:(BOOL)aBool;
    void play();
    void stop();
    void setPostingNotification(bool aBool);
    std::string soundPathIfNeedPlayingAtLoad() const;

// サウンド演奏終了時のdelegate
    void soundDidFinishPlaying(AudioPlayer* sound, bool aBool);

// 効果音設定変更時の通知を受ける。



    ~TYSoundController() override;
    std::string className() const override { return "TYSoundController"; }
};

//

extern const std::string TYSoundStartNotification;
extern const std::string TYSoundFinishNotification;
