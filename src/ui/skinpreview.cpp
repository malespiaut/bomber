#include "ui/skinpreview.h"
#include "core/bonus.h"
#include "platform/drawing.h"

//One line of each kind. In the last ones: crates that burn, blasts
enum PreviewRow
{
	ROW_WALLS,
	ROW_PLAYERS,
	ROW_CRATES,
	ROW_DEAD,
	ROW_BOMBS,
	ROW_BONUSES,
	ROW_BONUSES_2,
	ROW_BURNING,
	ROW_BLASTS
};

static Game MakeBoard(void)
{
	const uint8_t BONUSES[]={BONUS_LONGER_BLAST,BONUS_MORE_BOMBS,BONUS_LONGEST_BLAST,BONUS_SHORT_FUSE,BONUS_NORMAL_FUSE,BONUS_LONG_FUSE,
		BONUS_FAKE_BOMBS,BONUS_REMOTE_BOMBS,BONUS_NUCLEAR,BONUS_BLOW_UP_ALL,BONUS_TELEPORT,BONUS_MORE_MINES,BONUS_REVERSED_KEYS};
	Game G={};
	for(auto& Column: G.Tiles)
	{
		for(Tile& T: Column)
		{
			T.Type=TILE_FLOOR;
		}
	}
	for(int c=0;c<SKIN_PREVIEW.Width;c+=2)
	{
		G.Tiles[SKIN_PREVIEW.Left+c][SKIN_PREVIEW.Top+ROW_WALLS].Type=TILE_WALL;
		G.Tiles[SKIN_PREVIEW.Left+c][SKIN_PREVIEW.Top+ROW_CRATES].Type=TILE_CRATE;
	}
	int Cell=0;
	for(const uint8_t Bonus: BONUSES)
	{
		G.Tiles[SKIN_PREVIEW.Left+Cell%SKIN_PREVIEW.Width][SKIN_PREVIEW.Top+ROW_BONUSES+Cell/SKIN_PREVIEW.Width].Bonus=Bonus;
		Cell++;
	}
	SetFloorPictures(G);
	return G;
}

static void DrawPlayers(void)
{
	const uint8_t LOOKS[MAX_PLAYERS]={LOOK_DOWN,LOOK_LEFT,LOOK_RIGHT,LOOK_UP};
	for(int p=0;p<MAX_PLAYERS;p++)
	{
		Bomber P={};
		P.InGame=true;
		P.Color=p;
		P.X=(SKIN_PREVIEW.Left+2*p+0.5f)*SPRITE_SIZE;
		P.Y=(SKIN_PREVIEW.Top+ROW_PLAYERS+0.5f)*SPRITE_SIZE;
		P.Look=LOOKS[p];
		DrawPlayer(P,{false,false});
		P.Y=(SKIN_PREVIEW.Top+ROW_DEAD+0.5f)*SPRITE_SIZE;
		P.Look=LOOK_DEAD;
		DrawPlayer(P,{false,false});
	}
}

void DrawSkinPreview(void)
{
	static const Game BOARD=MakeBoard();
	const int NUM_BLASTS=4,NUM_BURNS=6;
	const uint8_t BOMBS[]={PICTURE_LONG,PICTURE_NORMAL,PICTURE_SHORT,PICTURE_LAST,PICTURE_REMOTE,PICTURE_MINE,PICTURE_MINE+1};
	const auto Column=[](int c) {return uint8_t(SKIN_PREVIEW.Left+c);};
	const auto Row=[](PreviewRow r) {return uint8_t(SKIN_PREVIEW.Top+r);};

	UseSprites(SpriteSet::Preview);
	DrawCells(BOARD,SKIN_PREVIEW);
	DrawPlayers();
	int Next=0;
	for(const uint8_t Picture: BOMBS)
	{
		Bomb B={};
		B.X=Column(Next++);
		B.Y=Row(ROW_BOMBS);
		B.Picture=Picture;
		DrawBomb(BOARD,0,B,{false,false});
	}
	for(int b=0;b<NUM_BURNS;b++)
	{
		DrawBlast({Column(b),Row(ROW_BURNING),uint8_t(b),1,0,0,TILE_CRATE});
	}
	for(int b=0;b<NUM_BLASTS;b++)
	{
		DrawBlast({Column(b),Row(ROW_BLASTS),uint8_t(b),1,0,0,TILE_FLOOR});
	}
	UseSprites(SpriteSet::Game);
}
