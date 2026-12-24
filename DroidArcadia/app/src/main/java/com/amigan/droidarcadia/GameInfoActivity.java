package com.amigan.droidarcadia;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.graphics.drawable.Drawable;
import android.os.Bundle;
import android.net.Uri;
import android.widget.ImageView;
import android.widget.TextView;

import androidx.core.content.ContextCompat;
import androidx.core.content.res.ResourcesCompat;

import java.nio.charset.StandardCharsets;

public class GameInfoActivity extends Activity
{   public native byte[] getautotext(int whichfield);
    public native int    getbox();
    public native int    getglyph();
    public native byte[] getgglink();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_gameinfo);

        if (MainActivity.lock)
        {   setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LOCKED);
        } else
        {   setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED);
        }

        TextView  gameinfo_name      = findViewById(R.id.gameinfo_name);
        ImageView gameinfo_box       = findViewById(R.id.gameinfo_box);
        TextView  gameinfo_credits   = findViewById(R.id.gameinfo_credits);
        TextView  gameinfo_reference = findViewById(R.id.gameinfo_reference);
        TextView  gameinfo_variant   = findViewById(R.id.gameinfo_variant);
        TextView  gameinfo_text      = findViewById(R.id.gameinfo_text);
        TextView  button_gameguide   = findViewById(R.id.button_gameguide);

        String   thestring1         = new String(getautotext(0), StandardCharsets.ISO_8859_1);
        gameinfo_name.setText(thestring1);

        String   thestring2         = new String(getautotext(1), StandardCharsets.ISO_8859_1);
        gameinfo_credits.setText(getResources().getString(R.string.creditsyear) + ": " + thestring2);
        
        String   thestring3         = new String(getautotext(2), StandardCharsets.ISO_8859_1);
        gameinfo_reference.setText(getResources().getString(R.string.reference) + ": " + thestring3);

        String   thestring4         = new String(getautotext(3), StandardCharsets.ISO_8859_1);
        gameinfo_variant.setText(getResources().getString(R.string.variant) + ": " + thestring4);

        String   thestring5         = new String(getautotext(4), StandardCharsets.ISO_8859_1);
        gameinfo_text.setText(thestring5);

        Drawable img;
        int      glyph = getglyph();
        switch (glyph)
        {
        // ARCADIA games
        case  0: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.tdattack); break;
        case  1: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.tdsoccer); break;
        case  2: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.homerun ); break;
        case  3: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.alieninv); break;
        case  4: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.astroinv); break;
        case  5: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.autorace); break;
        case  6: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.baseball); break;
        case  7: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.basketba); break;
        case  8: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.battle  ); break;
        case  9: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.blackjac); break;
        case 10: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.bowling ); break;
        case 11: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.capture ); break;
        case 12: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.cattrax ); break;
        case 13: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.circus  ); break;
        case 14: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.combat  ); break;
        case 15: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.crazycli); break;
        case 16: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.crazygob); break;
        case 17: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.dictiona); break;
        case 18: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.doraemon); break;
        case 19: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.drslump ); break;
        case 20: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.escape  ); break;
        case 21: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.football); break;
        case 22: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.frogger ); break;
        case 23: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.funkfish); break;
        case 24: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.golf    ); break;
        case 25: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.gundam  ); break;
        case 26: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.hobo    ); break;
        case 27: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.horserac); break;
        case 28: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.journey ); break;
        case 29: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.jumpbug ); break;
        case 30: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.jungler ); break;
        case 31: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.kotonoha); break;
        case 32: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.macross ); break;
        case 33: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.missilew); break;
        case 34: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.monaco  ); break;
        case 35: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.nibble  ); break;
        case 36: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.oceanbat); break;
        case 37: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.parashoo); break;
        case 38: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.pleiades); break;
        case 39: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.r2dtank ); break;
        case 40: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.redclash); break;
        case 41: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.robotkil); break;
        case 42: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.route16 ); break;
        case 43: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.soccer  ); break;
        case 44: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.sattack ); break;
        case 45: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.sbuster ); break;
        case 46: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.smission); break;
        case 47: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.sraiders); break;
        case 48: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.ssquadro); break;
        case 49: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.svulture); break;
        case 50: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.spiders ); break;
        case 51: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.superbug); break;
        case 52: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.tanksalo); break;
        case 53: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.tennis  ); break;
        case 54: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.theend  ); break;
        case 55: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.turtles ); break;
        case 56: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.boxing           ); break;
        case 57: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.brainquiz        ); break;
        case 58: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.breakaway        ); break;
        case 59: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.starchess        ); break;
        case 60: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.kedamaki         ); break;
        case 61: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.psymansion       ); break;
        case 62: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.windworld        ); break;

        // INTERTON games
        case 62 +  1: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_37bytes        ); break; // GL_I_37BYTE
        case 62 +  2: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_airsea         ); break; // GL_I_AIRSEA
        case 62 +  3: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_bowling        ); break; // GL_I_BOWLIN
        case 62 +  4: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_boxing         ); break; // GL_I_BOXING
        case 62 +  5: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_canabalt       ); break; // GL_I_CANABA
        case 62 +  6: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_capture        ); break; // GL_I_CAPTUR
        case 62 +  7: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_casino         ); break; // GL_I_CASINO
        case 62 +  8: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_circus         ); break; // GL_I_CIRCUS
        case 62 +  9: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_cockpit        ); break; // GL_I_COCKPI
        case 62 + 10: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_combat         ); break; // GL_I_COMBAT
        case 62 + 11: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_comecome       ); break; // GL_I_COMECO
        case 62 + 12: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_comefrutas     ); break; // GL_I_COMEFR
        case 62 + 13: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_cowboy         ); break; // GL_I_COWBOY
        case 62 + 14: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_crazycrab      ); break; // GL_I_CRAZYC
        case 62 + 15: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_flappybirds    ); break; // GL_I_FLAPPY
        case 62 + 16: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_golf           ); break; // GL_I_GOLF
        case 62 + 17: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_grandprix      ); break; // GL_I_GRANDP
        case 62 + 18: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_hangman        ); break; // GL_I_HANGMA
        case 62 + 19: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_headon         ); break; // GL_I_HEADON
        case 62 + 20: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_horseracing    ); break; // GL_I_HORSER
        case 62 + 21: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_hunting        ); break; // GL_I_HUNTIN
        case 62 + 22: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_hyperspace     ); break; // GL_I_HYPERS
        case 62 + 23: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_invaders       ); break; // GL_I_INVADE
        case 62 + 24: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_kaboom         ); break; // GL_I_KABOOM
        case 62 + 25: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_labyrinth      ); break; // GL_I_LABYRI
        case 62 + 26: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_laserattack    ); break; // GL_I_LASERA
        case 62 + 27: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_leapfrog       ); break; // GL_I_LEAPFR
        case 62 + 28: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_monsterman     ); break; // GL_I_MONMAN
        case 62 + 29: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_monstermunchers); break; // GL_I_MONMUN
        case 62 + 30: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_munchandcrunch ); break; // GL_I_MUNCHA
        case 62 + 31: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_musicalgames   ); break; // GL_I_MUSICA
        case 62 + 32: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_pinball        ); break; // GL_I_PINBAL
        case 62 + 33: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_shootout       ); break; // GL_I_SHOOTO
        case 62 + 34: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_soccer         ); break; // GL_I_SOCCER
        case 62 + 35: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_spacewar       ); break; // GL_I_SPACEW
        case 62 + 36: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_spacezap       ); break; // GL_I_SPACEZ
        case 62 + 37: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_superinvaders  ); break; // GL_I_SUPERI
        case 62 + 38: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_superspace     ); break; // GL_I_SUPERS
        case 62 + 39: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_treasurehunt   ); break; // GL_I_TREASU
        case 62 + 40: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_wintersports   ); break; // GL_I_WINTER
        case 62 + 41: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_mole           ); break; // GL_I_MOLE
        case 62 + 42: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_grid           ); break; // GL_I_GRID
        case 62 + 43: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.i_tomb           ); break; // GL_I_TOMB

        // ELEKTOR games
        case 62 + 43 +  1: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_aggressor      ); break; // GL_E_AGGRES
        case 62 + 43 +  2: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_amazone        ); break; // GL_E_AMAZON
        case 62 + 43 +  3: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_animateds      ); break; // GL_E_ANIMAT
        case 62 + 43 +  4: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_asteroids      ); break; // GL_E_ASTERO
        case 62 + 43 +  5: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_attackfromspace); break; // GL_E_ATTACK
        case 62 + 43 +  6: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_basketball     ); break; // GL_E_AMAZON
        case 62 + 43 +  7: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_burstingballoons);break; // GL_E_BURSTI
        case 62 + 43 +  8: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_cardtrick      ); break; // GL_E_CARDTR
        case 62 + 43 +  9: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_cargoship      ); break; // GL_E_CARGOS
        case 62 + 43 + 10: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_carrace        ); break; // GL_E_CARRAC
        case 62 + 43 + 11: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_catapult       ); break; // GL_E_CATAPU
        case 62 + 43 + 12: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_chicken        ); break; // GL_E_CHICKE
        case 62 + 43 + 13: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_christmastree  ); break; // GL_E_CHRIST
        case 62 + 43 + 14: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_circledrive    ); break; // GL_E_CIRCLE
        case 62 + 43 + 15: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_cosmicadventure); break; // GL_E_COSMIC
        case 62 + 43 + 16: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_destroyer      ); break; // GL_E_DESTRO
        case 62 + 43 + 17: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_enterprise     ); break; // GL_E_ENTERP
        case 62 + 43 + 18: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_enterprise2    ); break; // GL_E_ENTER2
        case 62 + 43 + 19: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_enterprise3    ); break; // GL_E_ENTER3
        case 62 + 43 + 20: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_explodingman   ); break; // GL_E_EXPLOD
        case 62 + 43 + 21: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_flyingpc       ); break; // GL_E_FLYING
        case 62 + 43 + 22: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_hamish         ); break; // GL_E_HAMISH
        case 62 + 43 + 23: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_helicopter     ); break; // GL_E_HELICO
        case 62 + 43 + 24: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_horseraces     ); break; // GL_E_HORSER
        case 62 + 43 + 25: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_hunting        ); break; // GL_E_HUNTIN
        case 62 + 43 + 26: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_invaders       ); break; // GL_E_INVADE
        case 62 + 43 + 27: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_jackpot        ); break; // GL_E_JACKPO
        case 62 + 43 + 28: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_labyrinth      ); break; // GL_E_LABYRI
        case 62 + 43 + 29: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_launchingenterprise);break;//GL_E_LAUNCH
        case 62 + 43 + 30: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_mazes          ); break; // GL_E_MAZES
        case 62 + 43 + 31: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_memory         ); break; // GL_E_MEMORY
        case 62 + 43 + 32: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_molebasher     ); break; // GL_E_MOLEBA
        case 62 + 43 + 33: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_moonlanding    ); break; // GL_E_MOONLA
        case 62 + 43 + 34: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_multipleobjects); break; // GL_E_MULTIP
        case 62 + 43 + 35: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_newton         ); break; // GL_E_NEWTON
        case 62 + 43 + 36: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_nim            ); break; // GL_E_NIM
        case 62 + 43 + 37: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_offshorefishing); break; // GL_E_OFFSHO
        case 62 + 43 + 38: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_omegalanding   ); break; // GL_E_OMEGAL
        case 62 + 43 + 39: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_painting       ); break; // GL_E_PAINTI
        case 62 + 43 + 40: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_penalty        ); break; // GL_E_PENALT
        case 62 + 43 + 41: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_piano          ); break; // GL_E_PIANO
        case 62 + 43 + 42: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_pilot          ); break; // GL_E_PILOT
        case 62 + 43 + 43: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_pinball        ); break; // GL_E_PINBALL
        case 62 + 43 + 44: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_pviart         ); break; // GL_E_PVIART
        case 62 + 43 + 45: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_queen          ); break; // GL_E_QUEEN
        case 62 + 43 + 46: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_raster         ); break; // GL_E_RASTER
        case 62 + 43 + 47: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_rockethunting  ); break; // GL_E_ROCKET
        case 62 + 43 + 48: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_seawar         ); break; // GL_E_SEAWAR
        case 62 + 43 + 49: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_snakesandladders);break; // GL_E_SNAKES
        case 62 + 43 + 50: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_snap           ); break; // GL_E_SNAP
        case 62 + 43 + 51: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_spacebattle    ); break; // GL_E_SPACEB
        case 62 + 43 + 52: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_spacescene     ); break; // GL_E_SPACES
        case 62 + 43 + 53: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_steamengine    ); break; // GL_E_STEAME
        case 62 + 43 + 54: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_submarines     ); break; // GL_E_SUBMAR
        case 62 + 43 + 55: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_survival       ); break; // GL_E_SURVIV
        case 62 + 43 + 56: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_tinytim        ); break; // GL_E_TINYTI
        case 62 + 43 + 57: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.e_ufoshooting    ); break; // GL_E_UFOSHO

        // machines
        case 62 + 43 + 57 + 1: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.arcadia    ); break;
        case 62 + 43 + 57 + 2: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.interton   ); break;
        case 62 + 43 + 57 + 3: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.elektor    ); break;
        case 62 + 43 + 57 + 4: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.astrowars  ); break;
        case 62 + 43 + 57 + 5: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.galaxia    ); break;
        case 62 + 43 + 57 + 6: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.laserbattle); break;
        case 62 + 43 + 57 + 7: img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.malzak     ); break;
        default:  img = ContextCompat.getDrawable(GameInfoActivity.this, R.drawable.generic    ); // should never happen
        }
        if (img != null)
        {   img.setBounds(0, 0, 32, 32);
            gameinfo_name.setCompoundDrawables(img, null, null, null);
        }

        glyph = getbox();
        switch (glyph)
        {
        // ARCADIA
        case  0     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_3dattack        , null); break;
        case  1     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_3dsoccer        , null); break;
        case  2     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_alieninvaders   , null); break;
        case  3     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_americanfootball, null); break;
        case  4     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_astroinvader    , null); break;
        case  5     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_autorace        , null); break;
        case  6     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_baseball        , null); break;
        case  7     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_basketball      , null); break;
        case  8     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_blackjackpoker  , null); break;
        case  9     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_3dbowling       , null); break;
        case 10     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_boxing          , null); break;
        case 11     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_brainquiz       , null); break;
        case 12     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_breakaway       , null); break;
        case 13     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_capture         , null); break;
        case 14     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_cattrax         , null); break;
        case 15     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_circus          , null); break;
        case 16     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_combat          , null); break;
        case 17     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_crazyclimber    , null); break;
        case 18     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_crazygobbler    , null); break;
        case 19     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_doraemon        , null); break;
        case 20     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_drslump         , null); break;
        case 21     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_escape          , null); break;
        case 22     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_frogger         , null); break;
        case 23     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_funkyfish       , null); break;
        case 24     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_golf            , null); break;
        case 25     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_grandslamtennis , null); break;
        case 26     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_gundam          , null); break;
        case 27     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_hobo            , null); break;
        case 28     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_horseracing     , null); break;
        case 29     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_jtron           , null); break;
        case 30     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_jumpbug         , null); break;
        case 31     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_jungler         , null); break;
        case 32     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_macross         , null); break;
        case 33     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_missilewar      , null); break;
        case 34     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_monacograndprix , null); break;
        case 35     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_nibblemen       , null); break;
        case 36     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_oceanbattle     , null); break;
        case 37     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_parashooter     , null); break;
        case 38     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_pleiades        , null); break;
        case 39     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_r2dtank         , null); break;
        case 40     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_redclash        , null); break;
        case 41     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_robotkiller     , null); break;
        case 42     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_route16         , null); break;
        case 43     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_soccer          , null); break;
        case 44     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_spaceattack     , null); break;
        case 45     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_spacemission    , null); break;
        case 46     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_spaceraiders    , null); break;
        case 47     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_spacesquadron   , null); break;
        case 48     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_spacevultures   , null); break;
        case 49     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_spiders         , null); break;
        case 50     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_starchess       , null); break;
        case 51     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_superbug        , null); break;
        case 52     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_supergobbler    , null); break;
        case 53     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_tanksalot       , null); break;
        case 54     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_tetris          , null); break;
        case 55     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_theend          , null); break;
        case 56     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_turtlesturpin   , null); break;
        case 57     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_journey         , null); break;
        case 58     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_kotonohatower   , null); break;
        case 59     : img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_windworld       , null); break;

        // INTERTON
        case 60 +  0: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_1               , null); break;
        case 60 +  1: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_2               , null); break;
        case 60 +  2: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_3               , null); break;
        case 60 +  3: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_4               , null); break;
        case 60 +  4: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_5               , null); break;
        case 60 +  5: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_6               , null); break;
        case 60 +  6: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_7               , null); break;
        case 60 +  7: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_8               , null); break;
        case 60 +  8: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_9               , null); break;
        case 60 +  9: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_10              , null); break;
        case 60 + 10: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_11              , null); break;
        case 60 + 11: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_12              , null); break;
        case 60 + 12: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_13              , null); break;
        case 60 + 13: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_14              , null); break;
        case 60 + 14: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_15              , null); break;
        case 60 + 15: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_16              , null); break;
        case 60 + 16: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_17              , null); break;
        case 60 + 17: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_18              , null); break;
        case 60 + 18: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_19              , null); break;
        case 60 + 19: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_20              , null); break;
        case 60 + 20: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_21              , null); break;
        case 60 + 21: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_22              , null); break;
        case 60 + 22: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_23              , null); break;
        case 60 + 23: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_24              , null); break;
        case 60 + 24: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_25              , null); break;
        case 60 + 25: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_26              , null); break;
        case 60 + 26: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_27              , null); break;
        case 60 + 27: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_28              , null); break;
        case 60 + 28: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_29              , null); break;
        case 60 + 29: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_30              , null); break;
        case 60 + 30: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_31              , null); break;
        case 60 + 31: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_32              , null); break;
        case 60 + 32: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_33              , null); break;
        case 60 + 33: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_36              , null); break;
        case 60 + 34: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_37              , null); break;
        case 60 + 35: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_38              , null); break;
        case 60 + 36: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_40              , null); break;
        case 60 + 37: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_49              , null); break;
        case 60 + 38: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_50              , null); break;
        case 60 + 39: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_51              , null); break;
        case 60 + 40: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_52              , null); break;
        case 60 + 41: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_53              , null); break;

        // ELEKTOR
        case 60 + 42 + 0: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_essrecord   , null); break;
        case 60 + 42 + 1: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_esstape     , null); break;
        case 60 + 42 + 2: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_book        , null); break;
        case 60 + 42 + 3: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_hocosoft    , null); break;
        case 60 + 42 + 4: img = ResourcesCompat.getDrawable(getResources(), R.drawable.box_hobbymodule , null); break;

        // all
        default:          img = null;
        }
        if (img != null)
        {   gameinfo_box.setImageDrawable(img);
        }

        button_gameguide.setOnClickListener((view) ->
        {   String linkpath      = new String(getgglink(), StandardCharsets.ISO_8859_1);
            Intent gglink_intent = new Intent(Intent.ACTION_VIEW, Uri.parse(linkpath));
            startActivity(gglink_intent);
        });
}   }
