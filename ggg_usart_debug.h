///===================================================================
/// File Name: ggg_usart_debug.h
/// Type     : STM32 C-header
/// Purpose  : Debug Helper
/// Version  : 1.0
///===================================================================
/// Description
///		* Debug helper for STM32. Uses the Nucleo LED2 and B1 switch
///		* Includes a half-duplex implementation of UART to COM3.
///		* Enables us to use printf() thru stdio.h.
///		* Included are function redirects for missing library calls
///		from stdio.h for printf when using arm-none-eabi-gcc -nostdlib
///   
///===================================================================
/// Revision History
/// Version/Date : V1.0 / 2025-Sep-26 / G.RUIZ
///		* Initial release
///===================================================================



#ifndef GGG_USART_DEBUG__
#define GGG_USART_DEBUG__

#include <stdint.h>

#define STM32F103xB
#include "stm32f1xx.h"


/// F103RB Nucleo LED2(PA5) and B1(PC13) switch
#define LED		( 0x01UL << 5	)
#define BUTTON	( 0x01UL << 13	)


/// @brief This uses the User LED on the Nucleo-103RB board
void init_led_switch( void )
{
	/// Enable GPIOA(LED) and GPIOC(Switch) clock
	MODIFY_REG( RCC->APB2ENR, ( RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPCEN ), ( RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPCEN ));

	/// PA5 settings: output 2MHz push-pull
	MODIFY_REG( GPIOA->CRL, ( GPIO_CRL_CNF5_Msk | GPIO_CRL_MODE5_Msk ), GPIO_CRL_MODE5_1 );
}

void led_on( void )
{
	SET_BIT( GPIOA->BSRR, GPIO_BSRR_BS5 );
}

void led_off( void )
{
	CLEAR_BIT( GPIOA->BSRR, GPIO_BSRR_BS5 );
	SET_BIT( GPIOA->BSRR, GPIO_BSRR_BR5 );
}


/// @brief Run USART2 as half-duplex (single wire) mode, baud rate 115200 bps
void init_debug_uart( void )
{
	/// Enable GPIOAx clock and ALTIO clock:
	MODIFY_REG( RCC->APB2ENR, ( RCC_APB2ENR_IOPAEN_Msk | RCC_APB2ENR_AFIOEN_Msk ), ( RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN ));

	/// Enable USART2EN clock enable:
	SET_BIT( RCC->APB1ENR, RCC_APB1ENR_USART2EN );
	
	/// Configure PB02 as USART2_TX:
	MODIFY_REG( GPIOA->CRL, ( GPIO_CRL_MODE2_Msk | GPIO_CRL_CNF2_Msk ), ( GPIO_CRL_MODE2_0 | GPIO_CRL_CNF2_1 ));	///A2 OUT

	/// Configure USART2 as single-wire:
	CLEAR_BIT( USART2->CR2, USART_CR2_LINEN );
	MODIFY_REG( USART2->CR3, ( USART_CR3_HDSEL_Msk | USART_CR3_SCEN_Msk | USART_CR3_IREN_Msk ), USART_CR3_HDSEL );

	/// Set baud rate: div = fclk / (16 * 115200) = 4.340278
	/// fraction = 16 * .340278 = 5.4448 ~ 5
	/// mantissa = 4
	/// brr = 0x45
	MODIFY_REG( USART2->BRR, 0xFFFF, 0x45UL );

	/// Transfer direction:
	SET_BIT( USART2->CR1, USART_CR1_TE );

	/// Enable USART2:
	SET_BIT( USART2->CR1, USART_CR1_UE );
}

/// @brief Perform UART write for character
static void debug_uart_write( uint8_t a )
{
	while( !READ_BIT( USART2->SR, USART_SR_TXE )){}
	WRITE_REG( USART2->DR, a & 0xFF );
}

/// @brief  Redirects printf() to uart_write
int __io_putchar( int ch )
{
	debug_uart_write( ch );
	return ch;
}

/// @brief	Redirects puts() to this when using arm-none-eabi-gcc with -nostdlib
static int puts( const char * str )
{
	uint32_t ptr = 0U;
	while( str[ptr] != '\0' )
	{
		__io_putchar( str[ptr] );
		ptr++;
	}

	return ptr;
}


#endif /* GGG_USART_DEBUG__ */