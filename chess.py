from PIL import Image, ImageDraw
import os

PIECE_FILES = {
    'r': 'turaneagra.png', 'n': 'calnegru.png', 'b': 'nebunegru.png',
    'q': 'reginaneagra.png', 'k': 'regenegru.png', 'p': 'pionengru.png',
    'R': 'turalba.png', 'N': 'calalb.png', 'B': 'nebunalb.png',
    'Q': 'reginaalba.png', 'K': 'regealb.png', 'P': 'pionalb.png'
}


def generate_board_image(fen_string, output_filename):
    #board dimension
    square_size = 60
    board_size = 8 * square_size

    light_square = (238, 238, 210)
    dark_square = (118, 150, 86)

    board_img = Image.new('RGB', (board_size, board_size))
    draw = ImageDraw.Draw(board_img)

    for row in range(8):
        for col in range(8):
            color = light_square if (row + col) % 2 == 0 else dark_square
            top_left = (col * square_size, row * square_size)
            bottom_right = ((col + 1) * square_size, (row + 1) * square_size)
            draw.rectangle([top_left, bottom_right], fill=color)

    # a FEN string looks like: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"
    ranks = fen_string.split(' ')[0].split('/')

    for row_idx, rank in enumerate(ranks):
        col_idx = 0
        for char in rank:
            if char.isdigit():
                col_idx += int(char)
            else:
                piece_path = PIECE_FILES[char]

                if os.path.exists(piece_path):
                    piece_img = Image.open(piece_path).convert("RGBA")
                    paste_pos = (col_idx * square_size, row_idx * square_size)
                    board_img.paste(piece_img, paste_pos, piece_img)
                else:
                    print(f"no image file")

                col_idx += 1

    board_img.save(output_filename, format="BMP")
    print(f"saved??")


opening_fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR"

midgame_fen = "r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/2N2N2/PPPP1PPP/R1BQK2R"

endgame_fen = "8/4k3/8/4P3/8/8/8/4K3"

# Generate the three images
generate_board_image(opening_fen, "test_opening.bmp")
generate_board_image(midgame_fen, "test_midgame.bmp")
generate_board_image(endgame_fen, "test_endgame.bmp")
