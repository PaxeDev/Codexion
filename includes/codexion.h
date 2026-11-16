/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:50 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/16 18:31:26 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdbool.h>
# include <stdlib.h>
# include <limits.h>
# include <string.h>
# include <stdio.h>

/*Represent a It depicts a coder standing in line
	to request a specific dongle.*/
typedef struct s_heap_node
{
	int					coder_id;
	long				priority;
	long				arrival_seq;
}						t_heap_node;

/*Manages the set of records (t_heap_node) waiting for a dongle.*/
typedef struct s_heap
{
	t_heap_node	*nodes;
	int			size;
	int			capacity;
}				t_heap;

/*Model each physical USB dongle. There are as many as there are coders.*/
typedef struct s_dongle
{
	int				id;
	bool			is_taken;
	long			available_at;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	t_heap			wait_queue;
}					t_dongle;

typedef struct s_sim	t_sim;

/* Represents a coder thread; links shared dongles and root simulation */
typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	t_dongle		*left_dongle;
	t_dongle		*right_dongle;
	long			last_compile_start;
	int				compile_count;
	pthread_mutex_t	state_mutex;
	t_sim			*sim;
}					t_coder;

typedef enum e_scheduler
{
	CDX_FIFO,
	CDX_EDF
}	t_scheduler;

typedef struct s_sim
{
	int				num_coders;
	long			time_to_burnout;
	long			time_to_compile;
	long			time_to_debug;
	long			time_to_refactor;
	int				must_compile;
	long			cooldown;
	long			start_time;
	t_scheduler		scheduler;
	bool			is_stopped;
	pthread_mutex_t	stop_mutex;
	pthread_mutex_t	log_mutex;
	t_dongle		*dongles;
	t_coder			*coders;
}					t_sim;
#endif
